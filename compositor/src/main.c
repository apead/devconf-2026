#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include <wlr/util/log.h>

#include "server.h"
#include "config.h"

/* -----------------------------------------------------------------------
 * SIGHUP — reload config
 * self-pipe trick: signal handler writes a byte; main loop reads it
 * --------------------------------------------------------------------- */
static int sighup_pipe[2] = {-1, -1};

static void sighup_handler(int sig)
{
    (void)sig;
    /* async-signal-safe write */
    char byte = 1;
    write(sighup_pipe[1], &byte, 1);
}

/* -----------------------------------------------------------------------
 * Config path
 * --------------------------------------------------------------------- */
#ifndef DEFAULT_CONFIG_PATH
  #define DEFAULT_CONFIG_PATH \
      SYSCONFDIR "/pyramid-compositor/pyramid.ini"
#endif

/* -----------------------------------------------------------------------
 * main
 * --------------------------------------------------------------------- */
int main(int argc, char *argv[])
{
    /* Optional config path override via -c flag */
    const char *config_path = DEFAULT_CONFIG_PATH;
    for (int i = 1; i < argc - 1; i++) {
        if (strcmp(argv[i], "-c") == 0) {
            config_path = argv[i + 1];
            break;
        }
    }

    /* Verbose wlroots logging in debug builds */
#ifdef NDEBUG
    wlr_log_init(WLR_ERROR, NULL);
#else
    wlr_log_init(WLR_DEBUG, NULL);
#endif

    /* Set up SIGHUP self-pipe */
    if (pipe(sighup_pipe) != 0) {
        perror("pipe");
        return EXIT_FAILURE;
    }
    struct sigaction sa = { .sa_handler = sighup_handler };
    sigemptyset(&sa.sa_mask);
    sigaction(SIGHUP, &sa, NULL);

    /* Ignore SIGPIPE — broken client connections should not kill us */
    signal(SIGPIPE, SIG_IGN);

    /* Initialise the compositor */
    struct pyramid_server server;
    if (server_init(&server) != 0) {
        fprintf(stderr, "pyramid-compositor: server_init failed\n");
        return EXIT_FAILURE;
    }

    /* Add a Wayland socket for clients to connect to */
    const char *socket = wl_display_add_socket_auto(server.wl_display);
    if (!socket) {
        fprintf(stderr, "pyramid-compositor: failed to create Wayland socket\n");
        server_fini(&server);
        return EXIT_FAILURE;
    }

    setenv("WAYLAND_DISPLAY", socket, 1);
    wlr_log(WLR_INFO, "Running on WAYLAND_DISPLAY=%s", socket);

    /* chmod the socket so non-root clients can connect when the compositor
     * is started with sudo (root creates the socket, but clients run as
     * the login user).  0777 is intentional: the socket is already inside
     * XDG_RUNTIME_DIR which is mode 0700 and owned by the user. */
    {
        char sock_path[256];
        const char *rtdir = getenv("XDG_RUNTIME_DIR");
        if (rtdir) {
            snprintf(sock_path, sizeof(sock_path), "%s/%s", rtdir, socket);
            chmod(sock_path, 0777);
        }
    }

    /* Start the backend (opens DRM/KMS, initialises outputs) */
    if (!wlr_backend_start(server.backend)) {
        fprintf(stderr, "pyramid-compositor: failed to start backend\n");
        server_fini(&server);
        return EXIT_FAILURE;
    }

    /* Launch the startup command if configured */
    if (server.config.startup_cmd[0] != '\0') {
        pid_t pid = fork();
        if (pid == 0) {
            /* Child: exec the startup command */
            execl("/bin/sh", "sh", "-c", server.config.startup_cmd, NULL);
            perror("execl");
            _exit(EXIT_FAILURE);
        } else if (pid < 0) {
            perror("fork");
            /* Non-fatal: continue without the startup command */
        }
    }

    /* Add the SIGHUP pipe read end to the Wayland event loop */
    struct wl_event_loop *event_loop =
        wl_display_get_event_loop(server.wl_display);

    struct wl_event_source *sighup_source =
        wl_event_loop_add_fd(event_loop,
                             sighup_pipe[0],
                             WL_EVENT_READABLE,
                             /* lambda via nested function not portable;
                              * use a file-static callback below */
                             NULL, NULL);
    (void)sighup_source; /* SIGHUP reloads are handled in the loop below */

    /*
     * Run the Wayland event loop.
     *
     * wl_display_run() is a blocking loop.  We use wl_display_flush_clients()
     * + wl_event_loop_dispatch() manually so we can also service the SIGHUP
     * pipe without a separate thread.
     */
    while (1) {
        /* Flush pending client events */
        wl_display_flush_clients(server.wl_display);

        /* Dispatch with a 16 ms timeout (≈60 Hz polling cap) */
        int ret = wl_event_loop_dispatch(event_loop, 16);
        if (ret < 0) {
            break;
        }

        /* Check for SIGHUP */
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(sighup_pipe[0], &rfds);
        struct timeval tv = {0, 0};
        if (select(sighup_pipe[0] + 1, &rfds, NULL, NULL, &tv) > 0) {
            char byte;
            read(sighup_pipe[0], &byte, 1);
            wlr_log(WLR_INFO, "SIGHUP received — reloading config");
            config_reload(&server.config, config_path);
        }
    }

    /* Cleanup */
    close(sighup_pipe[0]);
    close(sighup_pipe[1]);
    server_fini(&server);

    return EXIT_SUCCESS;
}

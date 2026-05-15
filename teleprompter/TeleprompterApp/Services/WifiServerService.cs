using System.Net;
using System.Net.Sockets;
using System.Text;

namespace TeleprompterApp.Services;

/// <summary>
/// Minimal HTTP/1.1 server using TcpListener (works on Android without root).
/// Routes:
///   GET  /        — HTML script editor page
///   POST /script  — update script text (form: text=...)
///   GET  /status  — JSON scroll status
/// INTERNET permission must be in AndroidManifest.xml (already present in scaffold).
/// LAN use only — no authentication.
/// </summary>
public sealed class WifiServerService : IDisposable
{
    private readonly IScriptStore _store;
    private TcpListener?          _listener;
    private CancellationTokenSource? _cts;

    public int  Port      { get; } = 8765;
    public bool IsRunning { get; private set; }

    public WifiServerService(IScriptStore store) => _store = store;

    // ── Lifecycle ────────────────────────────────────────────────────────────

    public void Start()
    {
        if (IsRunning) return;
        _cts      = new CancellationTokenSource();
        _listener = new TcpListener(IPAddress.Any, Port);
        _listener.Start();
        IsRunning = true;
        _ = AcceptLoopAsync(_cts.Token);
    }

    public void Stop()
    {
        _cts?.Cancel();
        _listener?.Stop();
        _listener  = null;
        IsRunning  = false;
    }

    // ── Accept loop ──────────────────────────────────────────────────────────

    private async Task AcceptLoopAsync(CancellationToken ct)
    {
        while (!ct.IsCancellationRequested)
        {
            try
            {
                var client = await _listener!.AcceptTcpClientAsync(ct);
                _ = HandleClientAsync(client, ct);
            }
            catch (OperationCanceledException) { break; }
            catch { /* transient accept error — keep running */ }
        }
    }

    // ── Per-request handler ──────────────────────────────────────────────────

    private async Task HandleClientAsync(TcpClient client, CancellationToken ct)
    {
        using (client)
        {
            try
            {
                var stream = client.GetStream();
                var (headers, bodyBytes) = await ReadHttpRequestAsync(stream, ct);
                if (string.IsNullOrEmpty(headers)) return;

                var firstLine = headers.Split("\r\n")[0].Split(' ');
                if (firstLine.Length < 2) return;

                var method = firstLine[0];
                var path   = firstLine[1].Split('?')[0]; // strip query string

                if (method == "POST" && path == "/script")
                {
                    // POST-Redirect-GET to avoid double-submit on browser refresh
                    var form = Encoding.UTF8.GetString(bodyBytes);
                    _store.ScriptText = FormDecode(
                        form.StartsWith("text=", StringComparison.Ordinal) ? form[5..] : form);
                    var redirect = "HTTP/1.1 303 See Other\r\nLocation: /\r\nContent-Length: 0\r\nConnection: close\r\n\r\n"u8.ToArray();
                    await stream.WriteAsync(redirect, ct);
                    return;
                }

                string body;
                string contentType;

                if (method == "GET" && path == "/")
                {
                    body        = BuildEditorHtml(_store.ScriptText);
                    contentType = "text/html; charset=utf-8";
                }
                else if (method == "GET" && path == "/status")
                {
                    body = $"{{\"isScrolling\":{_store.IsScrolling.ToString().ToLower()}," +
                           $"\"scriptLength\":{_store.ScriptText.Length}}}";
                    contentType = "application/json";
                }
                else
                {
                    body        = "Not Found";
                    contentType = "text/plain";
                }

                var bodyData   = Encoding.UTF8.GetBytes(body);
                var headerLine = $"HTTP/1.1 200 OK\r\nContent-Type: {contentType}\r\n" +
                                 $"Content-Length: {bodyData.Length}\r\nConnection: close\r\n\r\n";
                await stream.WriteAsync(Encoding.UTF8.GetBytes(headerLine), ct);
                await stream.WriteAsync(bodyData, ct);
            }
            catch { /* ignore per-connection errors */ }
        }
    }

    // ── HTTP request reader ──────────────────────────────────────────────────

    private static async Task<(string headers, byte[] body)> ReadHttpRequestAsync(
        NetworkStream stream, CancellationToken ct)
    {
        var  buf       = new byte[65536];
        int  total     = 0;
        int  headerEnd = -1;

        while (total < buf.Length)
        {
            int read = await stream.ReadAsync(buf.AsMemory(total), ct);
            if (read == 0) break;
            total += read;

            // Search for the end-of-headers marker \r\n\r\n
            int searchFrom = Math.Max(0, total - read - 3);
            for (int i = searchFrom; i <= total - 4; i++)
            {
                if (buf[i] == '\r' && buf[i + 1] == '\n' &&
                    buf[i + 2] == '\r' && buf[i + 3] == '\n')
                {
                    headerEnd = i + 4;
                    break;
                }
            }
            if (headerEnd >= 0) break;
        }

        if (headerEnd < 0) return (string.Empty, Array.Empty<byte>());

        var headersText = Encoding.UTF8.GetString(buf, 0, headerEnd);

        // Parse Content-Length
        int contentLength = 0;
        foreach (var line in headersText.Split("\r\n"))
            if (line.StartsWith("Content-Length:", StringComparison.OrdinalIgnoreCase))
                int.TryParse(line.Split(':')[1].Trim(), out contentLength);

        contentLength = Math.Min(contentLength, 1_048_576); // cap at 1 MB
        if (contentLength == 0) return (headersText, Array.Empty<byte>());

        // Collect body bytes (some may already be in buf past headerEnd)
        var bodyBuf      = new byte[contentLength];
        int alreadyRead  = Math.Min(total - headerEnd, contentLength);
        Array.Copy(buf, headerEnd, bodyBuf, 0, alreadyRead);
        int bodyRead = alreadyRead;

        while (bodyRead < contentLength)
        {
            int r = await stream.ReadAsync(bodyBuf.AsMemory(bodyRead), ct);
            if (r == 0) break;
            bodyRead += r;
        }

        return (headersText, bodyBuf[..bodyRead]);
    }

    // ── Helpers ──────────────────────────────────────────────────────────────

    private static string FormDecode(string s) =>
        Uri.UnescapeDataString(s.Replace('+', ' '));

    private static string HtmlEncode(string s) =>
        s.Replace("&", "&amp;")
         .Replace("<", "&lt;")
         .Replace(">", "&gt;")
         .Replace("\"", "&quot;");

    // $$""" (double-dollar raw string) lets CSS braces stand unescaped;
    // interpolations use {{expr}} syntax.
    private string BuildEditorHtml(string currentText) => $$"""
        <!DOCTYPE html>
        <html lang="en">
        <head>
          <meta charset="utf-8"/>
          <meta name="viewport" content="width=device-width,initial-scale=1"/>
          <title>Teleprompter Script</title>
          <style>
            *{box-sizing:border-box}
            body{font-family:system-ui,sans-serif;max-width:900px;margin:32px auto;padding:0 16px;background:#111;color:#eee}
            h1{font-size:1.4rem;margin-bottom:16px}
            textarea{width:100%;height:60vh;font-size:1rem;padding:12px;background:#222;color:#fff;border:1px solid #444;border-radius:6px;resize:vertical}
            button{margin-top:12px;padding:12px 28px;font-size:1rem;background:#1a73e8;color:#fff;border:none;border-radius:6px;cursor:pointer}
            button:hover{background:#1558b0}
            .hint{margin-top:10px;font-size:.85rem;color:#666}
          </style>
        </head>
        <body>
          <h1>&#128225; Teleprompter Script Editor</h1>
          <form method="POST" action="/script">
            <textarea name="text" placeholder="Paste or type your script here...">{{HtmlEncode(currentText)}}</textarea>
            <br/>
            <button type="submit">Send to Phone &#9654;</button>
          </form>
          <p class="hint">Connected &middot; port {{Port}} &middot; LAN only</p>
        </body>
        </html>
        """;

    public void Dispose() => Stop();
}

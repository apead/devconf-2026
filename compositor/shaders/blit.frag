/* blit.frag — Hologram pyramid compositor blit fragment shader
 *
 * Samples the virtual-desktop texture with a per-quadrant UV transform.
 * The transform encodes the combination of horizontal flip (needed to
 * compensate for the Pepper's Ghost mirror reflection) and the 0/90/180/270°
 * rotation that orients each quadrant towards its pyramid face.
 *
 * u_transform is a column-major mat3:
 *   uv_out = (u_transform * vec3(v_uv, 1.0)).xy
 *
 * Pixels that map outside [0,1]² are clamped to the edge by the sampler
 * (GL_CLAMP_TO_EDGE is set on the texture).
 */
precision mediump float;

uniform sampler2D u_texture;
uniform mat3      u_transform;
uniform float     u_brightness;

varying vec2 v_uv;

void main()
{
    vec2 uv = (u_transform * vec3(v_uv, 1.0)).xy;
    vec4 colour = texture2D(u_texture, uv);
    gl_FragColor = vec4(clamp(colour.rgb * u_brightness, 0.0, 1.0), colour.a);
}

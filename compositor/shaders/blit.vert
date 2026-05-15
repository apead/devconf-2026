/* blit.vert — Hologram pyramid compositor blit vertex shader
 *
 * Draws a fullscreen quad.  The UV coordinates are passed through to the
 * fragment shader, which applies the per-quadrant UV transform to produce
 * the correct flip / rotation for each pyramid face.
 *
 * Attribute layout:
 *   a_position — vec2 NDC position  (-1..1)
 *   a_uv       — vec2 texture coord (0..1)
 */
attribute vec2 a_position;
attribute vec2 a_uv;

varying vec2 v_uv;

void main()
{
    gl_Position = vec4(a_position, 0.0, 1.0);
    v_uv = a_uv;
}

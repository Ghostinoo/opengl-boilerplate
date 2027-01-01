#version 460 core

in vec3 vNormal;
in vec2 vUV;

uniform vec4 uColor;
uniform int uLit;
uniform sampler2D uTexture;
uniform int uHasTexture;
uniform vec2 uUVScale;
uniform vec2 uUVOffset;
uniform vec3 uSunDirection;
uniform vec3 uSunColor;
uniform vec3 uAmbient;

out vec4 FragColor;

void main()
{
  vec3 normal = normalize(vNormal);
  float diffuse = max(dot(normal, uSunDirection), 0.0);
  vec3 lighting = uAmbient + uSunColor * diffuse;
  if (uLit == 0) {
    lighting = vec3(1.0);
  }
  vec3 albedo = uColor.rgb;
  if (uLit != 0 && uHasTexture != 0) {
    albedo *= texture(uTexture, vUV * uUVScale + uUVOffset).rgb;
  }
  FragColor = vec4(albedo * lighting, uColor.a);
}

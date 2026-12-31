#version 460 core

in vec3 vNormal;

uniform vec4 uColor;
uniform int uLit;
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
  FragColor = vec4(uColor.rgb * lighting, uColor.a);
}

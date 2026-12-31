#include <gh/scene.hpp>

#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include <glad/glad.h>

#include <gh/buffers.hpp>
#include <gh/helpers/uniform.hpp>
#include <gh/shaders.hpp>

class Scene::Renderer
{
public:
  Renderer();

  void begin(
    const Camera& camera,
    const Vec4& backgroundColor,
    const Vec3& sunDirection,
    const Vec3& sunColor,
    const Vec3& ambient
  );
  void drawNode(const RigidNode& node);

private:
  struct CachedMesh
  {
    std::shared_ptr<const Mesh> mesh;
    std::unique_ptr<VAO> vao;
  };

  void drawLeaf(const Leaf& leaf);
  const VAO& getVAO(const std::shared_ptr<const Mesh>& mesh);

  ShaderProgram program;
  Uniform uModel;
  Uniform uViewProjection;
  Uniform uColor;
  Uniform uSunDirection;
  Uniform uSunColor;
  Uniform uAmbient;
  std::unordered_map<const Mesh*, CachedMesh> meshes;
};

Scene::Renderer::Renderer()
  : program({
      { ShaderType::Vertex, { "shaders/scene.vert" } },
      { ShaderType::Fragment, { "shaders/scene.frag" } }
    }),
    uModel("uModel", program),
    uViewProjection("uViewProjection", program),
    uColor("uColor", program),
    uSunDirection("uSunDirection", program),
    uSunColor("uSunColor", program),
    uAmbient("uAmbient", program)
{
}

void Scene::Renderer::begin(
  const Camera& camera,
  const Vec4& backgroundColor,
  const Vec3& sunDirection,
  const Vec3& sunColor,
  const Vec3& ambient
)
{
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glDisable(GL_CULL_FACE);
  glClearColor(
    backgroundColor.x,
    backgroundColor.y,
    backgroundColor.z,
    backgroundColor.w
  );
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  program.use();
  uViewProjection.set(camera.getViewProjection());
  uSunDirection.set(normalize(sunDirection));
  uSunColor.set(sunColor);
  uAmbient.set(ambient);
}

void Scene::Renderer::drawNode(const RigidNode& node)
{
  for (const auto& leaf : node.getLeaves()) {
    drawLeaf(*leaf);
  }
  for (const auto& child : node.getChildren()) {
    drawNode(*child);
  }
}

void Scene::Renderer::drawLeaf(const Leaf& leaf)
{
  uModel.set(leaf.getWorldMatrix());
  uColor.set(leaf.getColor());

  const std::shared_ptr<const Mesh>& mesh = leaf.getMesh();
  const VAO& vao = getVAO(mesh);
  vao.bind();
  glDrawElements(
    GL_TRIANGLES,
    static_cast<GLsizei>(mesh->indices.size()),
    GL_UNSIGNED_INT,
    nullptr
  );
}

const VAO& Scene::Renderer::getVAO(const std::shared_ptr<const Mesh>& mesh)
{
  const Mesh* key = mesh.get();
  const auto found = meshes.find(key);
  if (found != meshes.end()) {
    return *found->second.vao;
  }

  const VAO::BufferData vertexData{
    mesh->vertices.data(),
    mesh->vertices.size() * sizeof(Vertex),
    GL_STATIC_DRAW
  };
  const std::vector<VAO::VertexBufferConfig> configs = {
    {
      .attributes = {
        { "aPos", BufferDataType::Float, 3 },
        { "aNormal", BufferDataType::Float, 3 }
      },
      .bufferData = vertexData
    }
  };
  const VAO::BufferData indexData{
    mesh->indices.data(),
    mesh->indices.size() * sizeof(unsigned int),
    GL_STATIC_DRAW
  };

  auto vao = std::make_unique<VAO>(program, configs, indexData);
  CachedMesh cached{ mesh, std::move(vao) };
  auto inserted = meshes.emplace(key, std::move(cached));
  return *inserted.first->second.vao;
}

Scene::Scene() = default;
Scene::~Scene() noexcept = default;

Scene::Scene(Scene&& other) noexcept = default;

Scene& Scene::operator=(Scene&& other) noexcept = default;

RigidNode& Scene::rigid()
{
  roots.push_back(std::unique_ptr<RigidNode>(new RigidNode(nullptr)));
  return *roots.back();
}

void Scene::draw(const Camera& camera)
{
  if (!renderer) {
    renderer = std::make_unique<Renderer>();
  }
  renderer->begin(camera, backgroundColor, sunDirection, sunColor, ambient);
  for (const auto& root : roots) {
    renderer->drawNode(*root);
  }
}

void Scene::setBackgroundColor(const Vec4& newColor)
{
  backgroundColor = newColor;
}

void Scene::setSunDirection(const Vec3& direction)
{
  sunDirection = direction;
}

void Scene::setSunColor(const Vec3& newColor)
{
  sunColor = newColor;
}

void Scene::setAmbient(const Vec3& newAmbient)
{
  ambient = newAmbient;
}

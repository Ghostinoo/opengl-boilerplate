#include <gh/scene.hpp>

#include <cstddef>
#include <memory>
#include <unordered_map>
#include <utility>
#include <vector>

#include <glad/glad.h>

#include <gh/buffers.hpp>
#include <gh/helpers/uniform.hpp>
#include <gh/shaders.hpp>
#include <gh/textures.hpp>

namespace
{

GLenum toGlDrawMode(DrawMode mode)
{
  switch (mode) {
    case DrawMode::Triangles:
      return GL_TRIANGLES;
    case DrawMode::Lines:
      return GL_LINES;
    case DrawMode::LineStrip:
      return GL_LINE_STRIP;
    case DrawMode::LineLoop:
      return GL_LINE_LOOP;
    case DrawMode::Points:
      return GL_POINTS;
  }
  return GL_TRIANGLES;
}

} // namespace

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

  struct CachedDynamicMesh
  {
    std::shared_ptr<DynamicMesh> mesh;
    std::unique_ptr<VAO> vao;
    std::uint64_t revision = 0;
    std::size_t vertexCount = 0;
    std::size_t indexCount = 0;
  };

  void drawLeaf(const Leaf& leaf);
  void applyMaterial(const Leaf& leaf, DrawMode drawMode);
  std::unique_ptr<VAO> createVAO(
    const std::vector<Vertex>& vertices,
    const std::vector<unsigned int>& indices,
    BufferUsage usage
  );
  const VAO& getVAO(const std::shared_ptr<const Mesh>& mesh);
  const VAO& getDynamicVAO(const std::shared_ptr<DynamicMesh>& mesh);

  ShaderProgram program;
  Uniform uModel;
  Uniform uViewProjection;
  Uniform uColor;
  Uniform uLit;
  Uniform uTexture;
  Uniform uHasTexture;
  Uniform uUVScale;
  Uniform uUVOffset;
  Uniform uSunDirection;
  Uniform uSunColor;
  Uniform uAmbient;
  std::unique_ptr<Texture> defaultTexture;
  std::unordered_map<const Mesh*, CachedMesh> meshes;
  std::unordered_map<const DynamicMesh*, CachedDynamicMesh> dynamicMeshes;
};

Scene::Renderer::Renderer()
  : program({
      { ShaderType::Vertex, { "shaders/scene.vert" } },
      { ShaderType::Fragment, { "shaders/scene.frag" } }
    }),
    uModel("uModel", program),
    uViewProjection("uViewProjection", program),
    uColor("uColor", program),
    uLit("uLit", program),
    uTexture("uTexture", program),
    uHasTexture("uHasTexture", program),
    uUVScale("uUVScale", program),
    uUVOffset("uUVOffset", program),
    uSunDirection("uSunDirection", program),
    uSunColor("uSunColor", program),
    uAmbient("uAmbient", program)
{
  const unsigned char whitePixel[4] = { 255, 255, 255, 255 };
  defaultTexture = std::make_unique<Texture>(
    1,
    1,
    TextureFormat::Rgba8,
    whitePixel
  );
  uTexture.set(0);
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

  if (leaf.getDynamicMesh()) {
    const std::shared_ptr<DynamicMesh>& dynamicMesh = leaf.getDynamicMesh();
    const DrawMode drawMode = dynamicMesh->getDrawMode();
    const VAO& vao = getDynamicVAO(dynamicMesh);
    vao.bind();
    uLit.set(drawMode == DrawMode::Triangles ? 1 : 0);
    applyMaterial(leaf, drawMode);
    if (drawMode == DrawMode::Points) {
      glPointSize(3.0f);
    }
    glDrawElements(
      toGlDrawMode(drawMode),
      static_cast<GLsizei>(dynamicMesh->getIndices().size()),
      GL_UNSIGNED_INT,
      nullptr
    );
    return;
  }

  const std::shared_ptr<const Mesh>& mesh = leaf.getMesh();
  const DrawMode drawMode = mesh->drawMode;
  const VAO& vao = getVAO(mesh);
  vao.bind();
  uLit.set(drawMode == DrawMode::Triangles ? 1 : 0);
  applyMaterial(leaf, drawMode);
  if (drawMode == DrawMode::Points) {
    glPointSize(3.0f);
  }
  glDrawElements(
    toGlDrawMode(drawMode),
    static_cast<GLsizei>(mesh->indices.size()),
    GL_UNSIGNED_INT,
    nullptr
  );
}

void Scene::Renderer::applyMaterial(const Leaf& leaf, DrawMode drawMode)
{
  const std::shared_ptr<const Texture>& texture = leaf.getTexture();
  const bool textured = drawMode == DrawMode::Triangles && texture != nullptr;
  if (textured) {
    texture->bind(0);
  } else {
    defaultTexture->bind(0);
  }
  uHasTexture.set(textured ? 1 : 0);
  uUVScale.set(leaf.getUVScale());
  uUVOffset.set(leaf.getUVOffset());
}

std::unique_ptr<VAO> Scene::Renderer::createVAO(
  const std::vector<Vertex>& vertices,
  const std::vector<unsigned int>& indices,
  BufferUsage usage
)
{
  const VAO::BufferData vertexData{
    vertices.data(),
    vertices.size() * sizeof(Vertex),
    usage
  };
  const std::vector<VAO::VertexBufferConfig> configs = {
    {
      .attributes = {
        { "aPos", BufferDataType::Float, 3 },
        { "aNormal", BufferDataType::Float, 3 },
        { "aUV", BufferDataType::Float, 2 }
      },
      .bufferData = vertexData
    }
  };
  const VAO::BufferData indexData{
    indices.data(),
    indices.size() * sizeof(unsigned int),
    usage
  };
  return std::make_unique<VAO>(program, configs, indexData);
}

const VAO& Scene::Renderer::getVAO(const std::shared_ptr<const Mesh>& mesh)
{
  const Mesh* key = mesh.get();
  const auto found = meshes.find(key);
  if (found != meshes.end()) {
    return *found->second.vao;
  }

  auto vao = createVAO(mesh->vertices, mesh->indices, BufferUsage::StaticDraw);
  CachedMesh cached{ mesh, std::move(vao) };
  auto inserted = meshes.emplace(key, std::move(cached));
  return *inserted.first->second.vao;
}

const VAO& Scene::Renderer::getDynamicVAO(const std::shared_ptr<DynamicMesh>& mesh)
{
  const DynamicMesh* key = mesh.get();
  auto found = dynamicMeshes.find(key);
  if (found == dynamicMeshes.end()) {
    auto vao = createVAO(
      mesh->getVertices(),
      mesh->getIndices(),
      BufferUsage::DynamicDraw
    );
    CachedDynamicMesh cached;
    cached.mesh = mesh;
    cached.vao = std::move(vao);
    cached.revision = mesh->getRevision();
    cached.vertexCount = mesh->getVertices().size();
    cached.indexCount = mesh->getIndices().size();
    auto inserted = dynamicMeshes.emplace(key, std::move(cached));
    return *inserted.first->second.vao;
  }

  CachedDynamicMesh& cached = found->second;
  if (cached.revision == mesh->getRevision()) {
    return *cached.vao;
  }

  const std::vector<Vertex>& vertices = mesh->getVertices();
  const std::vector<unsigned int>& indices = mesh->getIndices();
  if (cached.vertexCount == vertices.size() && cached.indexCount == indices.size()) {
    cached.vao->getVBOs()[0].updateData(
      vertices.data(),
      vertices.size() * sizeof(Vertex)
    );
    cached.vao->getEBO().updateData(
      indices.data(),
      indices.size() * sizeof(unsigned int)
    );
  } else {
    cached.vao->getVBOs()[0].uploadData(
      vertices.data(),
      vertices.size() * sizeof(Vertex),
      BufferUsage::DynamicDraw
    );
    cached.vao->getEBO().uploadData(
      indices.data(),
      indices.size() * sizeof(unsigned int),
      BufferUsage::DynamicDraw
    );
    cached.vertexCount = vertices.size();
    cached.indexCount = indices.size();
  }
  cached.revision = mesh->getRevision();
  return *cached.vao;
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

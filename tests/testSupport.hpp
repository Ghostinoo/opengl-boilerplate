#pragma once

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <source_location>

#include <gh/exceptions.hpp>
#include <gh/math.hpp>

namespace test
{

inline int failures = 0;
inline int checks = 0;

inline void reportFailure(const char* description, const std::source_location& location)
{
  std::fprintf(
    stderr,
    "FAIL %s:%u: %s\n",
    location.file_name(),
    static_cast<unsigned int>(location.line()),
    description
  );
  ++failures;
}

inline bool near(float actual, float expected, float tolerance)
{
  return std::isfinite(actual) && std::isfinite(expected)
    && std::fabs(actual - expected) <= tolerance;
}

inline void check(
  bool condition,
  const char* description,
  std::source_location location = std::source_location::current()
)
{
  ++checks;
  if (!condition) {
    reportFailure(description, location);
  }
}

inline void checkNear(
  float actual,
  float expected,
  float tolerance,
  const char* description,
  std::source_location location = std::source_location::current()
)
{
  ++checks;
  if (!near(actual, expected, tolerance)) {
    std::fprintf(
      stderr,
      "FAIL %s:%u: %s (got %g, expected %g, tolerance %g)\n",
      location.file_name(),
      static_cast<unsigned int>(location.line()),
      description,
      actual,
      expected,
      tolerance
    );
    ++failures;
  }
}

inline void checkVec2(
  const Vec2& actual,
  const Vec2& expected,
  const char* description,
  float tolerance = 1e-4f,
  std::source_location location = std::source_location::current()
)
{
  ++checks;
  if (!near(actual.x, expected.x, tolerance) || !near(actual.y, expected.y, tolerance)) {
    std::fprintf(
      stderr,
      "FAIL %s:%u: %s (got (%g, %g), expected (%g, %g))\n",
      location.file_name(),
      static_cast<unsigned int>(location.line()),
      description,
      actual.x,
      actual.y,
      expected.x,
      expected.y
    );
    ++failures;
  }
}

inline void checkVec3(
  const Vec3& actual,
  const Vec3& expected,
  const char* description,
  float tolerance = 1e-4f,
  std::source_location location = std::source_location::current()
)
{
  ++checks;
  if (!near(actual.x, expected.x, tolerance)
      || !near(actual.y, expected.y, tolerance)
      || !near(actual.z, expected.z, tolerance)) {
    std::fprintf(
      stderr,
      "FAIL %s:%u: %s (got (%g, %g, %g), expected (%g, %g, %g))\n",
      location.file_name(),
      static_cast<unsigned int>(location.line()),
      description,
      actual.x,
      actual.y,
      actual.z,
      expected.x,
      expected.y,
      expected.z
    );
    ++failures;
  }
}

inline void checkVec4(
  const Vec4& actual,
  const Vec4& expected,
  const char* description,
  float tolerance = 1e-4f,
  std::source_location location = std::source_location::current()
)
{
  ++checks;
  if (!near(actual.x, expected.x, tolerance)
      || !near(actual.y, expected.y, tolerance)
      || !near(actual.z, expected.z, tolerance)
      || !near(actual.w, expected.w, tolerance)) {
    std::fprintf(
      stderr,
      "FAIL %s:%u: %s (got (%g, %g, %g, %g), expected (%g, %g, %g, %g))\n",
      location.file_name(),
      static_cast<unsigned int>(location.line()),
      description,
      actual.x,
      actual.y,
      actual.z,
      actual.w,
      expected.x,
      expected.y,
      expected.z,
      expected.w
    );
    ++failures;
  }
}

inline void checkMat4(
  const Mat4& actual,
  const Mat4& expected,
  const char* description,
  float tolerance = 1e-4f,
  std::source_location location = std::source_location::current()
)
{
  ++checks;
  for (std::size_t i = 0; i < actual.elements.size(); ++i) {
    if (!near(actual.elements[i], expected.elements[i], tolerance)) {
      std::fprintf(
        stderr,
        "FAIL %s:%u: %s (element %zu: got %g, expected %g)\n",
        location.file_name(),
        static_cast<unsigned int>(location.line()),
        description,
        i,
        actual.elements[i],
        expected.elements[i]
      );
      ++failures;
      return;
    }
  }
}

template <typename Error, typename Function>
inline void expectError(
  Function&& function,
  const char* description,
  std::source_location location = std::source_location::current()
)
{
  try {
    function();
    reportFailure(description, location);
  } catch (const Error&) {
    ++checks;
  } catch (...) {
    reportFailure(description, location);
  }
}

inline int finish(const char* suite)
{
  if (failures == 0) {
    std::printf("%s: %d checks passed\n", suite, checks);
    return 0;
  }
  std::fprintf(stderr, "%s: %d of %d checks failed\n", suite, failures, checks);
  return 1;
}

} // namespace test

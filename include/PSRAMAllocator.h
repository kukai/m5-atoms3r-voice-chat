/*
 * PSRAMAllocator.h
 *
 * Custom allocator for std::vector to use PSRAM instead of SRAM
 * This helps preserve limited SRAM for stack and high-speed operations
 */

#ifndef PSRAM_ALLOCATOR_H
#define PSRAM_ALLOCATOR_H

#include <Arduino.h>
#include <memory>

// PSRAM Allocator for std::vector and other STL containers
template <typename T>
class PSRAMAllocator {
public:
  using value_type = T;
  using pointer = T*;
  using const_pointer = const T*;
  using reference = T&;
  using const_reference = const T&;
  using size_type = std::size_t;
  using difference_type = std::ptrdiff_t;

  // Rebind allocator to different type
  template <typename U>
  struct rebind {
    using other = PSRAMAllocator<U>;
  };

  PSRAMAllocator() noexcept = default;

  template <typename U>
  PSRAMAllocator(const PSRAMAllocator<U>&) noexcept {}

  // Allocate memory from PSRAM
  pointer allocate(size_type n) {
    if (n == 0) {
      return nullptr;
    }

    size_type bytes = n * sizeof(T);
    void* ptr = ps_malloc(bytes);

    if (!ptr) {
      // Don't use Serial here - may be called during early initialization
      throw std::bad_alloc();
    }

    return static_cast<pointer>(ptr);
  }

  // Deallocate memory
  void deallocate(pointer p, size_type n) noexcept {
    if (p) {
      free(p);  // ps_malloc uses standard free()
    }
  }

  // Construct object
  template <typename U, typename... Args>
  void construct(U* p, Args&&... args) {
    new(p) U(std::forward<Args>(args)...);
  }

  // Destroy object
  template <typename U>
  void destroy(U* p) {
    p->~U();
  }

  // Maximum size
  size_type max_size() const noexcept {
    return ESP.getFreePsram() / sizeof(T);
  }
};

// Equality comparison
template <typename T1, typename T2>
bool operator==(const PSRAMAllocator<T1>&, const PSRAMAllocator<T2>&) noexcept {
  return true;
}

template <typename T1, typename T2>
bool operator!=(const PSRAMAllocator<T1>&, const PSRAMAllocator<T2>&) noexcept {
  return false;
}

#endif // PSRAM_ALLOCATOR_H

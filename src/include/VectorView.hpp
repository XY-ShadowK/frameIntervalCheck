#pragma once

#ifndef _VECTOR_VIEW_HPP_
#define _VECTOR_VIEW_HPP_

#include <type_traits>
#include <vector>
#include <cstddef>
#include <new>

template <typename T>
struct isStdVector : std::false_type {};
template <typename T, typename A>
struct isStdVector<std::vector<T, A>> : std::true_type {};

template <typename T>
inline constexpr bool isStdVectorV = isStdVector<T>::value;

template<typename Type1, typename Type2>
inline constexpr bool isConvertibleV = 
    sizeof(Type1) == sizeof(Type2)
    && alignof(Type1) == alignof(Type2)
    && std::is_trivially_copyable_v<Type1>
    && std::is_trivially_copyable_v<Type2>;

template<typename T>
class VectorView {
public:
    using SizeType = size_t;
private:
    T* const pView;
    const SizeType lengthView;
public:
    VectorView() = delete;
    VectorView(VectorView&&) = delete;
    VectorView& operator=(VectorView&&) = delete;

    template<typename TypeData
    , typename = std::enable_if_t<std::is_same_v<T, TypeData> || isConvertibleV<T, TypeData>>>
    VectorView(TypeData* const pData, const SizeType lengthData) noexcept : pView((T* const)pData), lengthView(lengthData) {}

    template<typename TypeContainer, typename TypeData = typename std::decay_t<TypeContainer>::value_type
    , typename = std::enable_if_t<
        isStdVectorV<TypeContainer>
        && (std::is_same_v<T, TypeData> || isConvertibleV<T, TypeData>)>>
    VectorView(const TypeContainer& container) noexcept : VectorView(const_cast<TypeData*>(container.data()), (SizeType)container.size()) {}

    template<typename TypeData
    , typename = std::enable_if_t<std::is_same_v<T, TypeData> || isConvertibleV<T, TypeData>>>
    VectorView(const VectorView<TypeData>& arrayView) noexcept : VectorView(arrayView.pView, arrayView.lengthView) {}

    template<typename TypeData
    , typename = std::enable_if_t<std::is_same_v<T, TypeData> || isConvertibleV<T, TypeData>>>
    const VectorView& operator=(const VectorView<TypeData>& arrayView) noexcept {
        if(this != &arrayView)
            new (this) VectorView(arrayView);
        return *std::launder(this);
    }

    const T& operator[](const SizeType pos) const noexcept {
        return *(pView + pos);
    }

    T& operator[](const SizeType pos) noexcept {
        return *(pView + pos);
    }

    SizeType size() const noexcept {
        return lengthView;
    }
    
    const T* begin() const noexcept {
        return pView;
    }

    const T* rbegin() const noexcept {
        return pView + lengthView;
    }

    const T* end() const noexcept {
        return rbegin();
    }

    const T* rend() const noexcept {
        return begin();
    }
    
    T* begin() noexcept {
        return pView;
    }

    T* rbegin() noexcept {
        return pView + lengthView;
    }

    T* end() noexcept {
        return rbegin();
    }

    T* rend() noexcept {
        return begin();
    }

};

#endif
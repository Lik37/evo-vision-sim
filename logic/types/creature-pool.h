#pragma once

#include <vector>
#include <cstdint>
#include <cstddef>
#include <shared_mutex>
#include <mutex>

#define SIZE_DEFAULT 1024

template <typename T>
class CreaturePool {
private:
    std::vector<T> items_;
    std::vector<uint8_t> alive_;
    std::vector<size_t> graves_;
    std::vector<T> addBuff_;
    mutable std::shared_mutex resizeMutex_;

public:
    class RenderGuard {
        private:
            std::shared_lock<std::shared_mutex> lock_;
            const std::vector<T>& itemsRef_;
            const std::vector<uint8_t>& aliveRef_;

        public:
            RenderGuard(const CreaturePool& vec)
                : lock_(vec.resizeMutex_), itemsRef_(vec.items_), aliveRef_(vec.alive_) {}

            RenderGuard(const RenderGuard&) = delete;
            RenderGuard& operator=(const RenderGuard&) = delete;
            RenderGuard(RenderGuard&&) noexcept = default;
            RenderGuard& operator=(RenderGuard&&) = delete;

            size_t size() const { return itemsRef_.size(); }
            bool isAlive(size_t ind) const { return aliveRef_[ind] != 0; }
            const T& operator[](size_t ind) const { return itemsRef_[ind]; }
    };

    explicit CreaturePool(size_t initialCapacity = SIZE_DEFAULT) {
        items_.reserve(initialCapacity);
        alive_.reserve(initialCapacity);
    }

    // безопасный доступ для рендера
    RenderGuard getRenderGuard() const {
        return RenderGuard(*this);
    }

    void add(const T& obj) {
        addBuff_.push_back(obj);
    }

    void kill(size_t ind) {
        if (ind < alive_.size() && alive_[ind]) {
            alive_[ind] = 0;
            graves_.push_back(ind);
        }
    }

    // применить все добавления
    void apply() {
        for (const auto& newObj : addBuff_) {
            if (!graves_.empty()) {
                size_t ind = graves_.back();
                graves_.pop_back();

                items_[ind] = newObj;
                alive_[ind] = 1;
            } else {
                if (items_.size() == items_.capacity()) { // ресайз
                    std::unique_lock<std::shared_mutex> resizeLock(resizeMutex_);
                    size_t newCap = items_.capacity() == 0 ? SIZE_DEFAULT : items_.capacity() * 2;
                    items_.reserve(newCap);
                    alive_.reserve(newCap);
                }
                items_.push_back(newObj);
                alive_.push_back(1);
            }
        }
        addBuff_.clear();
    }

    // применить все добавления и вернуть индексы вставленных элементов
    std::vector<size_t> applyIndexed() {
        std::vector<size_t> inds;
        inds.reserve(addBuff_.size());

        for (const auto& newObj : addBuff_) {
            if (!graves_.empty()) {
                size_t ind = graves_.back();
                graves_.pop_back();

                items_[ind] = newObj;
                alive_[ind] = 1;
                inds.push_back(ind);
            } else {
                if (items_.size() == items_.capacity()) { // ресайз
                    std::unique_lock<std::shared_mutex> resizeLock(resizeMutex_);
                    size_t newCap = items_.capacity() == 0 ? SIZE_DEFAULT : items_.capacity() * 2;
                    items_.reserve(newCap);
                    alive_.reserve(newCap);
                }
                size_t ind = items_.size();
                items_.push_back(newObj);
                alive_.push_back(1);
                inds.push_back(ind);
            }
        }
        addBuff_.clear();
        return inds;
    }

    void clear() {
        std::unique_lock<std::shared_mutex> resizeLock(resizeMutex_);
        items_.clear();
        alive_.clear();
        graves_.clear();
        addBuff_.clear();
    }

    size_t size() const { return alive_.size(); }
    size_t capacity() const { return alive_.capacity(); }
    size_t aliveCnt() const { return alive_.size() - graves_.size(); }
    bool isAlive(size_t ind) const { return alive_[ind] != 0; }

    T& operator[](size_t ind) { return items_[ind]; }
    const T& operator[](size_t ind) const { return items_[ind]; }
};

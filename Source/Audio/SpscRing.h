#pragma once
#include <array>
#include <atomic>
#include <cstddef>
#include <memory>
#include <mutex>
#include <utility>

namespace mhat
{
    // Cola circular sin bloqueos: UN productor y UN consumidor.
    template <typename T, std::size_t N>
    class SpscRing
    {
    public:
        bool push (T&& v) noexcept
        {
            const auto h = head.load (std::memory_order_relaxed);
            const auto n = (h + 1) % N;
            if (n == tail.load (std::memory_order_acquire))
                return false;
            buf[h] = std::move (v);
            head.store (n, std::memory_order_release);
            return true;
        }

        bool pop (T& v) noexcept
        {
            const auto t = tail.load (std::memory_order_relaxed);
            if (t == head.load (std::memory_order_acquire))
                return false;
            v = std::move (buf[t]);
            tail.store ((t + 1) % N, std::memory_order_release);
            return true;
        }

        bool empty() const noexcept { return tail.load (std::memory_order_acquire) == head.load (std::memory_order_acquire); }
        bool full() const noexcept { return (head.load (std::memory_order_acquire) + 1) % N == tail.load (std::memory_order_acquire); }

    private:
        std::array<T, N> buf {};
        std::atomic<std::size_t> head { 0 };
        std::atomic<std::size_t> tail { 0 };
    };

    // Relevo seguro de datos inmutables hilo de mensajes -> hilo de audio.
    //  - post(): hilo de mensajes. Entrega una nueva version.
    //  - poll(): hilo de audio. Adopta la ultima version; las anteriores se devuelven por otra cola.
    //  - releaseRetired(): hilo de mensajes. Libera las versiones retiradas (nunca se libera en audio).
    template <typename T>
    class Handoff
    {
    public:
        bool post (std::shared_ptr<const T> p)
        {
            std::lock_guard<std::mutex> g (producerLock);
            releaseLocked();
            return incoming.push (std::move (p));
        }

        void releaseRetired()
        {
            std::lock_guard<std::mutex> g (producerLock);
            releaseLocked();
        }

        void poll() noexcept
        {
            while (! incoming.empty() && ! outgoing.full())
            {
                std::shared_ptr<const T> next;
                incoming.pop (next);
                if (current != nullptr)
                    outgoing.push (std::move (current));
                current = std::move (next);
            }
        }

        const T* get() const noexcept { return current.get(); }

    private:
        void releaseLocked()
        {
            std::shared_ptr<const T> tmp;
            while (outgoing.pop (tmp))
                tmp.reset();
        }

        SpscRing<std::shared_ptr<const T>, 64> incoming;
        SpscRing<std::shared_ptr<const T>, 64> outgoing;
        std::shared_ptr<const T> current;   // propiedad del hilo de audio
        std::mutex producerLock;            // solo hilos que NO son de audio
    };
}

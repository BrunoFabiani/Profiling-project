#include <atomic>
#include <iostream>
#include <thread>
#include <windows.h>

int main()
{
    std::atomic<bool> stop{false};
    std::thread worker([&stop] {
        // Deliberately busy-wait so this thread stays visible in a CPU profile.
        while (!stop.load(std::memory_order_relaxed)) {
        }
    });

    std::cout << "PID: " << GetCurrentProcessId() << '\n'
              << "Worker is spinning. Press Enter to stop." << std::endl;
    std::cin.get();
    stop.store(true, std::memory_order_relaxed);
    worker.join();
}

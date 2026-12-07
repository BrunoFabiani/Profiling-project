#include <windows.h>
#include <tlhelp32.h>
//    HANDLE CreateToolhelp32Snapshot(
//        [in] DWORD dwFlags,
//        [in] DWORD th32ProcessID
//    );
#include <tchar.h>
#include <stdio.h>
#include <iostream>


double toMilliseconds(FILETIME time)
{
    ULARGE_INTEGER ticks{};
    ticks.LowPart = time.dwLowDateTime;
    ticks.HighPart = time.dwHighDateTime;
    return ticks.QuadPart / 10000.0;
}

//void doesnt return a value to its caller (obvious but i forgot bleh)
void getUsage(DWORD th32ThreadID){
    //files with the times/usages of the thread
    FILETIME Creation{}, Exit{}, KernelT{}, UserT{};

    //opens the thread and saves the HANDLE in thread variable
    HANDLE thread = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, th32ThreadID);
    if (thread == nullptr)
        return;

    BOOL success = GetThreadTimes(thread, &Creation, &Exit, &KernelT, &UserT);
    if (!success) {
        std::printf("GetThreadTimes failed (error %lu)\n", GetLastError());
    } else {
    std::printf("Thread %lu: kernel %.3f ms, user %.3f ms\n",
                th32ThreadID, toMilliseconds(KernelT), toMilliseconds(UserT));
    }

    CloseHandle(thread);
}


int main()
{
    //initia variables change later
    //DWORD --> double word (32-bit unesigned integer)
    DWORD pid{};
    THREADENTRY32 entry{};
    std::printf("Enter a process ID: ");
    if (std::scanf("%lu", &pid) != 1)
        return 1;

    std::printf("Listing threads for process ID: %lu\n", pid);

    // A handle can be anything from an integer index to a pointer to a resource in kernel space. The idea is that they provide an abstraction of a resource, so you don't need to know much about the resource itself to use it. (stackoverflowguy: Matthew Iselin)
    //snapshot of all programs im my pc

    //snapshot (important)
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS | TH32CS_SNAPTHREAD, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        std::printf("Snapshot failed (Windows error %lu)\n", GetLastError());
        return 1;
    }

    PROCESSENTRY32W processEntry{};
    processEntry.dwSize = sizeof(processEntry);

    if (Process32FirstW(snapshot, &processEntry)) {
        do {
            if (processEntry.th32ProcessID == pid) {
                std::printf("Process name: %ls\n", processEntry.szExeFile);
                break;
            }
        } while (Process32NextW(snapshot, &processEntry));
    }


    //leaving entry alone causes it to fail because windows reads dwSize to check the size of the structure it can write into. Leaving it at zero causes the call to fail. Fuck you windows (its probably like that in linux also idk).
    entry.dwSize = sizeof(entry);
    DWORD count = 0;
    //Thread32First list the thread based on snapshot and saves the result on a adress (here is entry because i put it there)
    BOOL success = Thread32First(snapshot, &entry);
    DWORD error = success ? ERROR_SUCCESS : GetLastError();

    std::printf("success is value %d\n", success);
    unsigned previewCount = 0;

    // return ListProcessThreads(pid) ? 0 : 1;
    //%lu is a format specifier used with the printf and scanf functions for dealing with unsigned long integer data types. It is used to format the output or input of unsigned long integers.
    while (success) {
        if (previewCount < 2) {
            std::printf("%lu\n", entry.th32ThreadID);
            std::printf("%lu\n", entry.th32OwnerProcessID);
            ++previewCount;
        }
        if (entry.th32OwnerProcessID == pid) {
            std::printf("Thread ID: %lu\n", entry.th32ThreadID);
            getUsage(entry.th32ThreadID);
            ++count;
        }
        success = Thread32Next(snapshot, &entry);
        if (!success)
            error = GetLastError();
        //goes to the next thread inside the snapshot
        //success = Thread32Next(snapshot, &entry);
        //if (!success)
        //    error = GetLastError();
        //if (previewCount == 1)
        //    std::printf("success is value %d\n", success);
    }

    CloseHandle(snapshot);

    if (error != ERROR_NO_MORE_FILES) {
        std::printf("Could not finish listing threads (Windows error %lu)\n", error);
        return 1;
    }
    std::printf("Found %lu threads for PID %lu.\n", count, pid);
    
    //test change later, triyng to see how windows handles acess to threads 

    //
    HANDLE process = OpenProcess(PROCESS_VM_READ, FALSE, pid);
    if (process == nullptr) {
        DWORD error = GetLastError();
        std::printf("OpenProcess failed (Windows error %lu)\n", error);
        return 1;
    }

    std::printf("Read access granted for PID %lu\n", pid);
    CloseHandle(process);


    return 0;
}

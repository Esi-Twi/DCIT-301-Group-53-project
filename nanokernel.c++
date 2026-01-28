// ============================================================================
// NANOKERNEL-BASED OPERATING SYSTEM
// Group 53 - Minimal Kernel with Maximum Modularity
// ============================================================================

#include <iostream>
#include <vector>
#include <queue>
#include <map>
#include <memory>
#include <chrono>
#include <functional>
#include <string>
#include <cstdint>

// ============================================================================
// SECTION 1: MINIMAL KERNEL - ADDRESS SPACES AND THREADS
// ============================================================================

// Address Space: Represents isolated memory regions for processes
class AddressSpace {
private:
    uint64_t baseAddress;
    uint64_t size;
    uint64_t id;
    
public:
    AddressSpace(uint64_t base, uint64_t sz, uint64_t identifier) 
        : baseAddress(base), size(sz), id(identifier) {}
    
    uint64_t getBase() const { return baseAddress; }
    uint64_t getSize() const { return size; }
    uint64_t getId() const { return id; }
    
    // Validate if an address is within this space
    bool isValidAddress(uint64_t addr) const {
        return addr >= baseAddress && addr < (baseAddress + size);
    }
};

// Thread: Minimal execution unit managed by the kernel
class Thread {
private:
    uint64_t threadId;
    uint64_t addressSpaceId;
    enum State { READY, RUNNING, BLOCKED, TERMINATED } state;
    uint64_t programCounter;
    uint64_t stackPointer;
    
public:
    Thread(uint64_t tid, uint64_t asId) 
        : threadId(tid), addressSpaceId(asId), 
          state(READY), programCounter(0), stackPointer(0) {}
    
    uint64_t getId() const { return threadId; }
    uint64_t getAddressSpaceId() const { return addressSpaceId; }
    State getState() const { return state; }
    
    void setState(State s) { state = s; }
    std::string getStateString() const {
        switch(state) {
            case READY: return "READY";
            case RUNNING: return "RUNNING";
            case BLOCKED: return "BLOCKED";
            case TERMINATED: return "TERMINATED";
            default: return "UNKNOWN";
        }
    }
};

// ============================================================================
// SECTION 2: EFFICIENT PRIMITIVE OPERATIONS
// ============================================================================

class PrimitiveOperations {
private:
    uint64_t operationCount;
    std::chrono::high_resolution_clock::time_point startTime;
    
public:
    PrimitiveOperations() : operationCount(0) {
        startTime = std::chrono::high_resolution_clock::now();
    }
    
    // Context switch primitive - extremely fast operation
    void contextSwitch(Thread* from, Thread* to) {
        operationCount++;
        if (from) from->setState(Thread::State::READY);
        if (to) to->setState(Thread::State::RUNNING);
    }
    
    // IPC (Inter-Process Communication) primitive
    bool sendMessage(uint64_t fromThread, uint64_t toThread, const std::string& msg) {
        operationCount++;
        std::cout << "  [IPC] Thread " << fromThread << " -> Thread " 
                  << toThread << ": " << msg << std::endl;
        return true;
    }
    
    // Memory mapping primitive
    bool mapMemory(uint64_t physAddr, uint64_t virtAddr, uint64_t size) {
        operationCount++;
        return true;
    }
    
    uint64_t getOperationCount() const { return operationCount; }
};

// ============================================================================
// SECTION 3: MINIMAL KERNEL IMPLEMENTATION
// ============================================================================

class NanoKernel {
private:
    std::map<uint64_t, std::shared_ptr<AddressSpace>> addressSpaces;
    std::map<uint64_t, std::shared_ptr<Thread>> threads;
    PrimitiveOperations primitives;
    uint64_t nextAsId;
    uint64_t nextThreadId;
    
public:
    NanoKernel() : nextAsId(1), nextThreadId(1) {
        std::cout << "\n[KERNEL] Nanokernel initialized with minimal functionality" << std::endl;
    }
    
    // Create a new address space
    uint64_t createAddressSpace(uint64_t base, uint64_t size) {
        uint64_t id = nextAsId++;
        addressSpaces[id] = std::make_shared<AddressSpace>(base, size, id);
        std::cout << "[KERNEL] Created Address Space " << id 
                  << " (Base: 0x" << std::hex << base 
                  << ", Size: 0x" << size << std::dec << ")" << std::endl;
        return id;
    }
    
    // Create a new thread
    uint64_t createThread(uint64_t addressSpaceId) {
        if (addressSpaces.find(addressSpaceId) == addressSpaces.end()) {
            std::cout << "[KERNEL ERROR] Invalid address space ID" << std::endl;
            return 0;
        }
        
        uint64_t id = nextThreadId++;
        threads[id] = std::make_shared<Thread>(id, addressSpaceId);
        std::cout << "[KERNEL] Created Thread " << id 
                  << " in Address Space " << addressSpaceId << std::endl;
        return id;
    }
    
    // Perform context switch between threads
    void switchContext(uint64_t fromId, uint64_t toId) {
        auto fromThread = threads.find(fromId);
        auto toThread = threads.find(toId);
        
        Thread* from = (fromThread != threads.end()) ? fromThread->second.get() : nullptr;
        Thread* to = (toThread != threads.end()) ? toThread->second.get() : nullptr;
        
        primitives.contextSwitch(from, to);
        std::cout << "[KERNEL] Context switch: Thread " << fromId 
                  << " -> Thread " << toId << std::endl;
    }
    
    PrimitiveOperations& getPrimitives() { return primitives; }
    
    std::map<uint64_t, std::shared_ptr<Thread>>& getThreads() { return threads; }
};

// ============================================================================
// SECTION 4: USER-SPACE SCHEDULER (POLICY MOVED TO USER SPACE)
// ============================================================================

class UserSpaceScheduler {
private:
    std::queue<uint64_t> readyQueue;
    NanoKernel& kernel;
    uint64_t currentThread;
    std::string schedulingPolicy;
    
public:
    UserSpaceScheduler(NanoKernel& k, const std::string& policy = "Round-Robin") 
        : kernel(k), currentThread(0), schedulingPolicy(policy) {
        std::cout << "\n[USER-SPACE SCHEDULER] Initialized with " 
                  << policy << " policy" << std::endl;
    }
    
    void addThread(uint64_t threadId) {
        readyQueue.push(threadId);
        std::cout << "[SCHEDULER] Thread " << threadId << " added to ready queue" << std::endl;
    }
    
    void schedule() {
        if (readyQueue.empty()) {
            std::cout << "[SCHEDULER] No threads to schedule" << std::endl;
            return;
        }
        
        uint64_t nextThread = readyQueue.front();
        readyQueue.pop();
        
        if (currentThread != 0) {
            readyQueue.push(currentThread); // Re-add current thread
        }
        
        kernel.switchContext(currentThread, nextThread);
        currentThread = nextThread;
    }
    
    std::string getPolicy() const { return schedulingPolicy; }
};

// ============================================================================
// SECTION 5: USER-SPACE MEMORY MANAGER
// ============================================================================

class UserSpaceMemoryManager {
private:
    struct MemoryBlock {
        uint64_t startAddr;
        uint64_t size;
        bool allocated;
        uint64_t ownerId;
    };
    
    std::vector<MemoryBlock> memoryPool;
    uint64_t totalMemory;
    uint64_t usedMemory;
    
public:
    UserSpaceMemoryManager(uint64_t totalMem) 
        : totalMemory(totalMem), usedMemory(0) {
        // Initialize with one large free block
        memoryPool.push_back({0, totalMem, false, 0});
        std::cout << "\n[USER-SPACE MEMORY MANAGER] Initialized with " 
                  << totalMem << " bytes" << std::endl;
    }
    
    uint64_t allocate(uint64_t size, uint64_t ownerId) {
        for (auto& block : memoryPool) {
            if (!block.allocated && block.size >= size) {
                // Split block if necessary
                if (block.size > size) {
                    MemoryBlock newBlock = {
                        block.startAddr + size,
                        block.size - size,
                        false,
                        0
                    };
                    memoryPool.push_back(newBlock);
                    block.size = size;
                }
                
                block.allocated = true;
                block.ownerId = ownerId;
                usedMemory += size;
                
                std::cout << "[MEMORY MANAGER] Allocated " << size 
                          << " bytes at 0x" << std::hex << block.startAddr 
                          << std::dec << " to owner " << ownerId << std::endl;
                return block.startAddr;
            }
        }
        
        std::cout << "[MEMORY MANAGER ERROR] Out of memory" << std::endl;
        return 0;
    }
    
    void deallocate(uint64_t address) {
        for (auto& block : memoryPool) {
            if (block.startAddr == address && block.allocated) {
                block.allocated = false;
                usedMemory -= block.size;
                std::cout << "[MEMORY MANAGER] Deallocated " << block.size 
                          << " bytes at 0x" << std::hex << address << std::dec << std::endl;
                return;
            }
        }
        std::cout << "[MEMORY MANAGER ERROR] Invalid address" << std::endl;
    }
    
    void printStatus() const {
        std::cout << "\n[MEMORY STATUS]" << std::endl;
        std::cout << "  Total Memory: " << totalMemory << " bytes" << std::endl;
        std::cout << "  Used Memory: " << usedMemory << " bytes" << std::endl;
        std::cout << "  Free Memory: " << (totalMemory - usedMemory) << " bytes" << std::endl;
        std::cout << "  Utilization: " << (usedMemory * 100.0 / totalMemory) << "%" << std::endl;
    }
};

// ============================================================================
// SECTION 6: KERNEL OVERHEAD MEASUREMENT
// ============================================================================

class KernelOverheadMeasurement {
private:
    std::chrono::high_resolution_clock::time_point startTime;
    std::chrono::high_resolution_clock::time_point endTime;
    
public:
    void startMeasurement() {
        startTime = std::chrono::high_resolution_clock::now();
    }
    
    void endMeasurement() {
        endTime = std::chrono::high_resolution_clock::now();
    }
    
    double getOverheadMicroseconds() const {
        auto duration = std::chrono::duration_cast<std::chrono::microseconds>(
            endTime - startTime);
        return duration.count();
    }
    
    void printOverhead(const std::string& operation) const {
        std::cout << "[OVERHEAD] " << operation << ": " 
                  << getOverheadMicroseconds() << " μs" << std::endl;
    }
};

// ============================================================================
// SECTION 7: MODULAR COMPONENTS DEMONSTRATION
// ============================================================================

// Modular File System (can be loaded/unloaded)
class ModularFileSystem {
private:
    bool loaded;
    std::map<std::string, std::string> files;
    
public:
    ModularFileSystem() : loaded(false) {}
    
    void load() {
        loaded = true;
        std::cout << "\n[MODULE] File System loaded" << std::endl;
    }
    
    void unload() {
        loaded = false;
        files.clear();
        std::cout << "[MODULE] File System unloaded" << std::endl;
    }
    
    bool createFile(const std::string& name, const std::string& content) {
        if (!loaded) return false;
        files[name] = content;
        std::cout << "[FILE SYSTEM] Created file: " << name << std::endl;
        return true;
    }
    
    bool isLoaded() const { return loaded; }
};

// Modular Network Stack (can be loaded/unloaded)
class ModularNetworkStack {
private:
    bool loaded;
    
public:
    ModularNetworkStack() : loaded(false) {}
    
    void load() {
        loaded = true;
        std::cout << "[MODULE] Network Stack loaded" << std::endl;
    }
    
    void unload() {
        loaded = false;
        std::cout << "[MODULE] Network Stack unloaded" << std::endl;
    }
    
    bool sendPacket(const std::string& data) {
        if (!loaded) return false;
        std::cout << "[NETWORK] Sent packet: " << data << std::endl;
        return true;
    }
    
    bool isLoaded() const { return loaded; }
};

// ============================================================================
// SECTION 8: MAIN DEMONSTRATION
// ============================================================================

int main() {
    std::cout << "============================================================" << std::endl;
    std::cout << "   NANOKERNEL-BASED OPERATING SYSTEM - GROUP 53" << std::endl;
    std::cout << "   Demonstrating Minimal Kernel with Maximum Modularity" << std::endl;
    std::cout << "============================================================" << std::endl;
    
    // Initialize the nanokernel
    NanoKernel kernel;
    
    // DEMONSTRATION 1: Address Spaces and Threads
    std::cout << "\n--- DEMO 1: MINIMAL KERNEL (Address Spaces & Threads) ---" << std::endl;
    uint64_t as1 = kernel.createAddressSpace(0x1000, 0x10000);
    uint64_t as2 = kernel.createAddressSpace(0x20000, 0x10000);
    
    uint64_t thread1 = kernel.createThread(as1);
    uint64_t thread2 = kernel.createThread(as1);
    uint64_t thread3 = kernel.createThread(as2);
    
    // DEMONSTRATION 2: User-Space Scheduler
    std::cout << "\n--- DEMO 2: USER-SPACE SCHEDULER ---" << std::endl;
    UserSpaceScheduler scheduler(kernel, "Round-Robin");
    scheduler.addThread(thread1);
    scheduler.addThread(thread2);
    scheduler.addThread(thread3);
    
    std::cout << "\nPerforming scheduling cycles:" << std::endl;
    for (int i = 0; i < 5; i++) {
        std::cout << "\nCycle " << (i + 1) << ":" << std::endl;
        scheduler.schedule();
    }
    
    // DEMONSTRATION 3: User-Space Memory Manager
    std::cout << "\n--- DEMO 3: USER-SPACE MEMORY MANAGER ---" << std::endl;
    UserSpaceMemoryManager memManager(1024 * 1024); // 1MB
    
    uint64_t addr1 = memManager.allocate(4096, thread1);
    uint64_t addr2 = memManager.allocate(8192, thread2);
    uint64_t addr3 = memManager.allocate(2048, thread3);
    
    memManager.printStatus();
    
    memManager.deallocate(addr2);
    memManager.printStatus();
    
    // DEMONSTRATION 4: Efficient Primitive Operations
    std::cout << "\n--- DEMO 4: EFFICIENT PRIMITIVE OPERATIONS ---" << std::endl;
    KernelOverheadMeasurement overhead;
    
    overhead.startMeasurement();
    kernel.getPrimitives().sendMessage(thread1, thread2, "Hello from Thread 1");
    kernel.getPrimitives().sendMessage(thread2, thread3, "Hello from Thread 2");
    overhead.endMeasurement();
    overhead.printOverhead("IPC Operations");
    
    // DEMONSTRATION 5: Kernel Overhead Measurement
    std::cout << "\n--- DEMO 5: KERNEL OVERHEAD MEASUREMENT ---" << std::endl;
    overhead.startMeasurement();
    for (int i = 0; i < 1000; i++) {
        kernel.switchContext(thread1, thread2);
    }
    overhead.endMeasurement();
    std::cout << "[MEASUREMENT] 1000 context switches took: " 
              << overhead.getOverheadMicroseconds() << " μs" << std::endl;
    std::cout << "[MEASUREMENT] Average per context switch: " 
              << (overhead.getOverheadMicroseconds() / 1000.0) << " μs" << std::endl;
    
    std::cout << "\n[STATISTICS] Total primitive operations: " 
              << kernel.getPrimitives().getOperationCount() << std::endl;
    
    // DEMONSTRATION 6: Extreme Modularity
    std::cout << "\n--- DEMO 6: EXTREME MODULARITY ---" << std::endl;
    ModularFileSystem fileSystem;
    ModularNetworkStack networkStack;
    
    std::cout << "\nLoading modules dynamically:" << std::endl;
    fileSystem.load();
    fileSystem.createFile("test.txt", "Hello World");
    
    networkStack.load();
    networkStack.sendPacket("Test packet data");
    
    std::cout << "\nUnloading modules:" << std::endl;
    fileSystem.unload();
    networkStack.unload();
    
    // Final Summary
    std::cout << "\n============================================================" << std::endl;
    std::cout << "                    SUMMARY" << std::endl;
    std::cout << "============================================================" << std::endl;
    std::cout << "✓ Minimal kernel implemented (address spaces + threads)" << std::endl;
    std::cout << "✓ All policy moved to user space (scheduler + memory manager)" << std::endl;
    std::cout << "✓ Efficient primitive operations demonstrated" << std::endl;
    std::cout << "✓ Kernel overhead measured and minimized" << std::endl;
    std::cout << "✓ Extreme modularity achieved (loadable components)" << std::endl;
    std::cout << "============================================================\n" << std::endl;
    
    return 0;
}
# RPC_ART

A high-performance C++ RPC framework based on Reactor (epoll) and Thread Pool, communicating over the `lhl_ipc` kernel driver. It supports concurrent multi-process, multi-service communications.

## Project Structure
* `include/rpc/`: Framework header files (`IpcThread.h`, `ServiceRegistry.h`, `FrontProxyNode.h`, `BackProxy.h`, `rpc_macros.h`).
* `src/`: Framework source files.
* `example/`: Multi-service, multi-process RPC demos.

## Usage

### 1. Build the Library and Examples
Make sure the `lhl_ipc` kernel module is loaded first.
Then compile the static library and examples:
```bash
make clean && make all
```

### 2. Run the Examples
The binaries will be generated under `out/bin/`.

* **Start Server Process 1** (hosts `calculator_service` and `greeter_service`):
  ```bash
  ./out/bin/server_process1
  ```

* **Start Server Process 2** (hosts `math_ext_service` and `counter_service`):
  ```bash
  ./out/bin/server_process2
  ```

* **Run Client Process** (initiates concurrent multi-threaded RPC requests to all services):
  ```bash
  ./out/bin/client_process
  ```

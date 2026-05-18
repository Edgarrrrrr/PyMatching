# Teco SDAA C Notes for AI-Assisted PyMatching Porting

This note extracts the SDAA C rules needed when porting PyMatching's C++
decoder path to a Teco accelerator. It is intentionally implementation
oriented and should be preferred over the full PDF when generating code.

Source: `ref/SDAA C编程指南_v3.1.0.pdf`.

## Execution Model

- The program is split into Host code and Device code.
- Host code runs on the CPU. It selects the device, allocates Global memory,
  copies data, launches kernels, synchronizes, copies results back, and frees
  Global memory.
- Device code runs on the Teco AI accelerator. A computing array is an SPA and
  the computing cores inside it are SPEs.
- SDAA C follows an SPMD model. SPEs in the same SPA run the same kernel code.
  Use `threadIdx` to identify the current SPE and `threadDim` to get the number
  of SPEs in the SPA.
- For the first PyMatching port, use only one SPE logically:
  - launch a kernel normally,
  - immediately return from all SPEs except `threadIdx == 0`,
  - keep all algorithmic state owned by SPE 0 until correctness is established.

## Kernel Syntax

- Device kernels are marked with `__global__`.
- A `__global__` function must return `void`.
- Kernels are launched from Host code with `kernel<<<placeHolder, stream>>>(...)`.
  The `stream` argument can be omitted. The `placeHolder` value currently has no
  practical meaning in the SDAA C programming guide examples.
- Device helper functions and Device globals are marked with `__device__`.
- Host functions can be marked with `__host__`, but that annotation can be
  omitted.
- SDAA runtime and built-in Device functions are in the `sdaa` namespace. Use
  `using namespace sdaa;` in `.scpp` files when following vendor examples.

## Host Runtime Pattern

Use this shape for offload wrappers:

1. `sdaaGetDeviceCount` to verify a device is present when needed.
2. `sdaaSetDevice(device_id)` to select the target SPA/device.
3. `sdaaMalloc` for every Device Global buffer.
4. `sdaaMemcpy(..., sdaaMemcpyHostToDevice)` for graph snapshots and inputs.
5. Launch the `__global__` kernel.
6. `sdaaDeviceSynchronize()` before reading results.
7. `sdaaMemcpy(..., sdaaMemcpyDeviceToHost)` for output buffers.
8. `sdaaFree` all Global allocations on every path that allocated them.

Keep the Host wrapper separate from PyMatching's normal CPU path so the default
build remains usable without the Teco SDK.

## Memory Model

- Host memory is ordinary CPU memory.
- Device Global memory is shared by the SPA and is allocated with `sdaaMalloc`.
  It has large capacity but slower access from SPEs.
- Each SPE has private SPM memory. It is fast but small and must be managed
  carefully.
- Device-side `malloc` and `free` allocate and release SPM heap memory. Requests
  are automatically 64-byte aligned. The guide states a maximum allocatable SPM
  heap block of `0x3AC00` bytes.
- `__local__` declares SPM local storage. It is global in scope and cannot be
  initialized at declaration.
- `__scoped_local__` can force Device stack variables into SPM when
  `--stack-on-global` is enabled. Do not use it in recursive code.
- PyMatching graph snapshots should be flat POD arrays in Global memory. The
  Device kernel may copy small working sets into SPM, but should not try to use
  PyMatching's pointer-heavy CPU objects directly.

## Device Data Movement

- `sdaaMemcpy` is for Host memory to/from Device Global memory.
- Device-side `memcpy` moves data within one SPA between Global and SPM, Global
  and Global, or SPM and SPM on the same SPE.
- Device-side `memcpy_async` plus `memcpy_wait` supports non-blocking DMA
  between Global and SPM.
- `memcpy_stride` supports strided copies, but stride units are constrained and
  striding is only supported on Global memory. SPM-to-SPM strided copies should
  be treated as unsupported.
- `check_memcpy` and `check_memcpy_stride` can validate DMA arguments and report
  illegal address, overlap, and SPM oversize conditions.
- Different SPEs' SPM memories cannot be copied with plain `memcpy`; use RMA or
  Broadcast only after the single-SPE version is correct.

## Synchronization and Debugging

- `sync_threads()` synchronizes all SPEs in the current SPA. It must only appear
  in code paths all participating SPEs can reach.
- `ThreadGroup` can restrict synchronization or broadcast to selected SPEs. This
  is not needed in the first single-SPE port.
- `SDAA_SYNC_PRINT=1` makes SPE printing ordered by SPE id. This is useful for
  debugging kernels, but kernel printing should not be part of correctness tests.

## Device-Side C++ Restrictions

Do not use these in Device code:

- C++ exceptions or `try`/`catch`.
- RTTI.
- STL containers or algorithms.
- `new`.
- Global object constructors/destructors.
- Local static variables.
- File I/O.
- Process termination APIs such as `exit` and `atexit`.
- C++ native atomics. Use SDAA C atomic APIs if atomics become necessary.
- Host/Device virtual table crossing.
- Variadic `__global__` functions.

Implication for PyMatching: the existing `Mwpm`, `GraphFlooder`, `DetectorNode`,
arena, and queue objects are CPU-only as written. Device code must use flat
structs, indices instead of pointers, explicit capacities, and integer status
codes instead of exceptions.

## Build Notes

- Standalone SDAA C examples are compiled with:

  ```bash
  tecocc input.scpp -o output.out
  ```

- PyMatching should keep Teco support behind an opt-in build flag such as
  `PYMATCHING_ENABLE_TECO`.
- The default PyMatching build must not require `tecocc` or SDAA runtime headers.
- Teco-specific sources should be isolated under
  `src/pymatching/sparse_blossom/teco/`.
- A Teco-enabled build should fail early with a clear CMake error if `tecocc` or
  the required runtime libraries are missing.

## Porting Guidance for PyMatching

- Keep graph construction, DEM loading, Python bindings, and all UserGraph
  mutation on the CPU.
- Snapshot the fixed `MatchingGraph` after `UserGraph::to_mwpm`.
- Use integer node ids and CSR-like adjacency arrays on the Device:
  - `node_offsets[num_nodes + 1]`,
  - `neighbor_nodes[num_edges]` with `UINT64_MAX` for boundary,
  - `neighbor_weights[num_edges]`,
  - `neighbor_observables[num_edges]`,
  - boundary and negative-weight metadata as flat arrays.
- Treat correlations, reweighting, more than 64 observables, and multi-SPE
  parallelism as follow-up phases after the single-SPE non-correlated path is
  validated.
- Until the Device decoder is complete, Host adapters should expose explicit
  availability and result status instead of silently claiming acceleration.

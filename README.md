# DevDriver

This repo houses code owned by the DevDriver team.

## Communication APIs

### ddNet

Provides a way for applications to acquire a `DDNetConnection` handle for use with other APIs. A handle is produced by connecting to a `ddRouter` owned network.

### ddSocket

Low-level networking functionality used to send and receive byte-streams. Requires a `DDNetConnection`.

### ddRouter

Functionality for managing user-mode routers. Routers are responsible for moving messages between clients on their network. Applications and drivers can connect to this network via `ddNet`.

### ddRpc

High-level abstraction over `ddSocket` that exposes a remote procedure call interface. Includes a utility that generates boilerplate client/server code. Requires a `DDNetConnection`.

### ddEvent

High-level abstraction over `ddSocket` that exposes an asynchronous event notification interface. Allows applications to remotely discover and configure events supported by the target. Requires a `DDNetConnection`.

### ddTool

Foundation for module based tooling. Supports dynamically loading tool modules and provides streamlined access to the network for module implementations.

### GPU profiling trace diagnostics

Set `DDLoggerApi::SetLogLevel` to `DD_LOG_LVL_INFO` to see `[DDGpuProfiling]` trace-stage diagnostics.
Messages include the client ID, input timeout and numeric capture configuration, parameter and BeginTrace request
results, an aggregate EndTrace polling summary, successful header acquisition, transfer totals, writer results,
abort requests, and the final ExecuteTrace result and stage. Polling is summarized once, not logged per attempt.

A successful BeginTrace request does not confirm that the driver started capturing. `budgetExhausted` refers to
the existing EndTrace polling budget, while `elapsedMs` measures wall-clock time with a monotonic clock.
The input timeout is logged as supplied; zero is not reinterpreted as an unlimited wait.
Transfer totals count chunks and bytes received by the writer callback, including a chunk the writer rejects.
The normal sentinel/EndOfStream conversion is logged separately from the final result; diagnostics do not
change existing result or abort semantics. Connection state is a snapshot, not a disconnect reason.
`headerStatus=unconfirmed` means EndTrace did not return a successful header; its API does not expose
whether a failed call received a header carrying an error or failed before receiving one.

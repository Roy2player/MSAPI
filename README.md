# MSAPI

MSAPI is a modular, high-performance C++26 library for building Linux-based microservice and macrosystem architectures. It provides internal protocols, utilities, and server logic for efficient, scalable system development.

- ✅ Has no dependencies on third-party libraries.
- ✅ Is thoroughly documented.
- ✅ Is well covered by unit and end-to-end tests.

[PHILOSOPHY.md](PHILOSOPHY.md) - Describes the vision, conceptual foundations, and engineering reasoning behind the project.
[STRUCTURE.md](STRUCTURE.md) - Overview of the project structure and organization.

## 🔧 Building

To build library follow next simple steps:

```bash
cd library/build
cmake -DCMAKE_BUILD_TYPE=Release .
cmake --build . -j $(nproc)
```

- ***Build system:*** CMake 3.13+
- ***Compiler:*** GCC 16.2.1+
- ***Runtime:*** Linux (POSIX threads, Linux sockets)
- Pure C++ standard library

Number of bash scripts are available in the [bash/](bash/) folder to simplify building process and performance analysis.

- ***MSAPI_PATH*** variable should be set to the root of the MSAPI repository.
- ***MSAPI_BUILD_PROFILE*** selects `Fast` which disables forced inlining for short edit-build-test cycles, `Debug` and `Release` keep forced inlining enabled by default. The scripts default to `Debug`.
- ***MSAPI_ALWAYS_INLINE*** accepts `YES` or `NO` to override forced inlining for the library, apps and tests.
- ***MSAPI_GCC*** can specify the GCC compiler to be used.

See [CMakeListsCommonOptions.txt](library/build/CMakeListsCommonOptions.txt) for more details.

## 🧩 Features & structure

### [Server Framework](library/source/server/)

- [**Server:**](library/source/server/server.inl) Asynchronous communication ability provider with independent connections lifecycle management.
- [**Application:**](library/source/server/application.h) Provides customization ability via parameters and current-state model to manage application behavior.
- [**Authorization:**](library/source/server/authorization.inl) Generic asynchronous account management and authentication.
- [**Connection:**](library/source/server/connection.inl) Asynchronous connection wrapper with statistics. Allows to change functional behavior.
- [**Recv buffer:**](library/source/server/recvBuffer.inl) Recv buffer manager for particular connection.

### [Protocols](library/source/protocol/)

- [**Object protocol:**](library/source/protocol/object.inl) Transfers simple copyable objects using stream and filter model.
- [**Standard protocol:**](library/source/protocol/standard.h) Handles dynamic-size messages as array of key-value pairs.
- [**HTTP protocol:**](library/source/protocol/http.h) HTTP message parsing and producing, redirects and keyed static file lookup.
- [**WebSocket protocol:**](library/source/protocol/webSocket.inl) Implementation of data and parallel execution safe functional abstractions for 13 version (RFC 6455) WebSocket protocol.
- [**WebSocket events protocol:**](library/source/protocol/webSocketEvents.inl) Parallel execution distributing model which works on top of web socket protocol with json payload, supports single and stream events with filters. Uses [Authorization](library/source/server/authorization.inl) to control data access rights.

### [Utility Modules](library/source/help/)

- [**Log:**](library/source/help/log.h) Multiple log levels and console/file outputs.
- [**Time:**](library/source/help/time.h) Time utilities and event scheduling.
- [**HTML:**](library/source/help/html.h) Parser module.
- [**JSON:**](library/source/help/json.h) Parser and producer module.
- [**Table:**](library/source/help/table.h) Data structure.
- [**Lock:**](library/source/help/lock.inl) Mutexes and atomic locks to manage concurrency.
- [**IO:**](library/source/help/io.inl) Filesystem I/O utilities.
- [**Helper:**](library/source/help/helper.h) Miscellaneous utilities for common tasks.
- [**Meta:**](library/source/help/meta.inl) Static enum translation, type helpers, and compile-time utilities.
- [**SHA256:**](library/source/help/sha256.inl) SHA-256 hashing implementation.
- [**SHA1:**](library/source/help/sha1.inl) SHA-1 hashing implementation.
- [**Static string:**](library/source/help/basicSString.inl) Functional static string container with explicit null termination.
- [**Persistence:**](library/source/help/persistence.inl) Functional abstractions to keep containers persisted in binary format on disk.

### [Testing Framework](library/source/test/)

Unit and integration test utilities with thread-safe assertions and ability to run servers as daemons.

## 🖥️ Frontend

[Manager app](apps/manager/source/manager.h) for orchestrating custom apps on the same host, with a user-friendly web interface, authorization and data access control capabilities, with live data transferring via web socket.

- ***Web Interface:*** Manage applications through an intuitive, web-based UI.
- ***Installed Application Management:*** Automatically detect, register, and manage applications from a configuration file.
- ***Application Lifecycle Management:*** Create, modify, delete, run, pause, and monitor applications seamlessly.
- ***Dynamic Metadata Handling:*** Metadata is automatically generated by the C++ library and dynamically managed, ensuring the frontend loads only the relevant data when needed.
- ***Customizable Parameters:*** Modify application parameters with built-in validation and error handling.
- ***Real-Time Updates:*** Monitor and change system state in real time via web socket with single and stream events with filters.
- ***Window Snapping:*** Drag and resize views with automatic snapping to other views or window borders.
- ***Logging Configuration:*** Customize logging options, including log levels, console/file output, and log file rotation by day.
- ***Error Handling:*** Provides mechanisms to handle invalid operations or configurations, ensuring robustness and reliability.
- ***Full Customization:*** Define each view using unique HTML templates on top of standardized structures, further customizable with CSS and extendable via JavaScript.

MSAPI frontend provides a modular set of views for managing, configuring, and interacting with MSAPI applications and their parameters through a unified web interface.

### 🎬 Preview

![MSAPI Manager preview](apps/manager/MSAPI_Manager_preview.gif)

 **Scenario:** Load page -> open created apps view (some apps were created before) -> attempt to create app -> login -> create app -> search for app by type filter -> create app view -> run app -> interact with run app.

### [JS Core](apps/manager/web/js/core/)

- [**View:**](apps/manager/web/js/core/view.js) Abstraction for UI views, supporting creation, movement, resizing, snapping, maximizing, hiding, closing, and error handling.
- [**Table:**](apps/manager/web/js/core/table.js) Dynamic table creation and management, supporting mutable and immutable tables, validation, and custom column types.
- [**Grid:**](apps/manager/web/js/core/grid.js) Represents a grid with pool of rendered rows with sorting, filtering, and column/row operations.
- [**Timer:**](apps/manager/web/js/core/timer.js) Timestamp input handling, normalization, and validation with timezone support.
- [**Duration:**](apps/manager/web/js/core/duration.js) Duration input parsing, normalization, and validation for multiple time units.
- [**Select:**](apps/manager/web/js/core/select.js) Custom select input with searchable options, validation, and dynamic metadata integration.
- [**WebSocket handler:**](apps/manager/web/js/core/webSocketHandler.js) Client implementation of events protocol to interact with [server](library/source/protocol/webSocketEvents.inl).

### [JS Help](apps/manager/web/js/help/)

- [**Helper:**](apps/manager/web/js/help/helper.js) Utility functions for type limits, validation, formatting, deep equality, and more.
- [**Dynamic:**](apps/manager/web/js/help/dynamic.js) Helpers to add interface dynamic.

### [JS Testing Framework](apps/manager/web/js/test/)

- [**Server simulator:**](apps/manager/web/js/test/serverSimulator.js) Server's behavior simulator.
- [**Test runner:**](apps/manager/web/js/test/testRunner.js) Test execution controller, assertions result tracker.

### [Default views](apps/manager/web/js/views/)

- [**Installed apps:**](apps/manager/web/js/views/installedApps.js) Displays a grid of installed MSAPI applications.
- [**Created apps:**](apps/manager/web/js/views/createdApps.js) Shows a grid of created/running apps with parameters and action buttons.
- [**New app:**](apps/manager/web/js/views/newApp.js) Presents a form for creating new applications.
- [**Modify app:**](apps/manager/web/js/views/modifyApp.js) Allows modification of application parameters.
- [**App view:**](apps/manager/web/js/views/appView.js) Embeds the application’s custom UI in an iframe.
- [**Table view:**](apps/manager/web/js/views/tableView.js) Displays a read-only MSAPI table for a given parameter.
- [**Select view:**](apps/manager/web/js/views/selectView.js) Provides a searchable, case-sensitive select dialog for choosing parameter values.
- [**Grid column settings view:**](apps/manager/web/js/views/gridColumnSettingsView.js) Offers a settings panel for grid columns, including alignment, sorting, and filtering options.
- [**Account:**](apps/manager/web/js/views/account.js) View to display logging and sign up forms, manage account and its information.
- [**Palette:**](apps/manager/web/js/views/palette.js) Compares existing light and dark color tokens with interactive UI examples.

## ⚖️ License

This software is licensed under the **Polyform Noncommercial License 1.0.0**, see [LICENSE.md](LICENSE.md).
You may use, copy, modify, and distribute it for noncommercial purposes only.

For commercial use, please contact: [msapi.info@mail.ru](mailto:msapi.info@mail.ru)

## 🤝 Contributing

Contributions are welcome!

By contributing to this repository, you agree to the [Contributor License Agreement](CONTRIBUTING.md).

### [Guidelines](guidelines/)

Project has a set of guidelines to ensure following best practices, maintain code quality and consistency.

New code must follow the current guidelines. Changes to the guidelines do not require immediate refactoring of the entire codebase. Existing code should be brought into compliance as part of ongoing maintenance.

- [**Code general:**](guidelines/codeGeneral.md) General engineering rules.
- [**Code style:**](guidelines/codeStyle.md) Naming conventions and code formatting expectations.
- [**Code syntax:**](guidelines/codeSyntax.md) Syntax and declaration rules.
- [**Concurrency:**](guidelines/concurrency.md) Locking patterns and thread-safety requirements.
- [**Doxygen documentation:**](guidelines/doxygenDocumentation.md) Required documentation structure, content, and conventions.
- [**File Organization:**](guidelines/fileOrganization.md) Inlinable library layout, structure of .inl files, and test compilation units.
- [**Logging:**](guidelines/logging.md) Logging levels, message style, and runtime logging guidance.

## 🤖 Agents Workflow

MSAPI is an AI-friendly project that embraces AI as a valuable tool for improving code quality and accelerating project development while maintaining engineering standards.

The project defines a structured engineering workflow for collaboration between Agents and Engineers.

- [**Agent Instructions:**](AGENTS.md) Repository-wide instructions and entry point for Agents.
- [**Processes:**](processes/) Approaches and procedures supporting autonomous engineering work.

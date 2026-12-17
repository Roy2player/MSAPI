# MSAPI repository structure

Description of the MSAPI repository structure and its organization of applications, libraries, tests, and other resources.

## Tree

```text
MSAPI/
├── .github/
│   └── workflows/
├── apps/
│   └── <application>/
├── bash/
├── build/
    └── <profile>/
        └── <configuration>/
├── guidelines/
├── library/
│   ├── build/
│   └── source/
│       ├── help/
│       ├── protocol/
│       ├── server/
│       └── test/
├── make/
├── processes/
├── tests/
│   ├── integration/
│   │   └── <scenario>/
│   └── unit/
│       └── <component>/
├── .clang-format
├── .gitignore
├── .mdlrc
├── AGENTS.md
├── CONTRIBUTING.md
├── LICENSE.md
├── Makefile
├── PHILOSOPHY.md
├── README.md
└── STRUCTURE.md
```

## Layout

Each native application and each C++ test suite has its own source directory. The [root Makefile](Makefile) builds them all.

### Application

General layout for a native application project within the `apps/` directory:

```text
apps/<application>/
├── build/
│   └── <executable>
├── data/ # Application-specific data files
├── logs/ # Application-specific log files
├── source/
│   └── main.cpp
└── web/ # Browser assets, when applicable
    ├── html/
    │   └── index.html
    ├── css/
    ├── images/
    └── js/
```

### Test

Unit suites live under `tests/unit/<component>/`, and integration suites live under `tests/integration/<scenario>/`. Both follow the same project layout.

```text
tests/<category>/<suite>/
├── build/
│   └── <executable>
└── source/
    └── main.cpp
```

## JS Frontend

Frontend is part of the manager application:

```text
apps/manager/web/
├── css/
├── html/
│   └── index.html
├── images/
└── js/
    ├── core/
    ├── help/
    ├── test/
    ├── tests/
    └── views/
```

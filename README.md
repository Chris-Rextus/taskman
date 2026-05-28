# taskman

A fast, keyboard-friendly task management desktop application for Linux, written in C++ with Qt6 and SQLite. taskman organises your work into time-scoped boards — today, this week, this month, this year, and someday — so you always know what demands your attention right now without losing sight of the bigger picture.

---

## Table of Contents

1. [Overview](#overview)
2. [Features](#features)
3. [Screenshots](#screenshots)
4. [Architecture](#architecture)
5. [Project Structure](#project-structure)
6. [Data Model](#data-model)
7. [Building from Source](#building-from-source)
8. [Running taskman](#running-taskman)
9. [Usage Guide](#usage-guide)
10. [Configuration](#configuration)
11. [Keyboard Shortcuts](#keyboard-shortcuts)
12. [Development Guide](#development-guide)
13. [Roadmap](#roadmap)
14. [Contributing](#contributing)
15. [License](#license)

---

## Overview

taskman is a native Linux desktop application that solves one specific problem: keeping track of tasks across different time horizons without the overhead of a full project management suite or the fragility of text files. It is intentionally not a calendar, not a time tracker, and not a collaboration tool. It stores everything locally in a single SQLite database file and requires no account, no network connection, and no background service.

The application is written entirely in C++17, uses Qt6 Widgets for the GUI, and relies on Qt's built-in SQLite driver for persistence. The only external dependency is `qtbase` from vcpkg, which bundles all three (Qt Widgets, Qt SQL, and the SQLite plugin) in a single manifest entry.

### Why C++?

Python-based task managers are common but carry a measurable startup and rendering cost. taskman targets sub-100ms cold start on any modern Linux machine, zero CPU usage at idle, and instant response to every interaction. C++ with Qt6 achieves this without compromising on a polished, native-feeling UI.

### Why Qt6 instead of GTK?

Qt6 offers tighter C++ integration than GTK (no GObject boilerplate), ships its own SQL abstraction layer that includes a production-quality SQLite driver, and produces self-contained builds that work across distributions without worrying about GTK theme engine differences. Qt's stylesheet system (`QSS`) also makes visual customisation straightforward without touching C++.

---

## Features

### Version 0.1.0 (first prototype)

- **Scope-based boards** — tasks are organised into five scopes: Today, This Week, This Month, This Year, and Someday. Switching scopes is instant; the database is queried on demand.
- **Task cards** — each task is displayed as a card widget showing its title, optional description excerpt, due date (if set), and current status. Cards are vertically stacked in a scrollable area.
- **Inline editing** — double-clicking a card title turns it into an editable text field in place. Pressing Enter or clicking away saves the change immediately to the database.
- **One-click completion** — a checkbox on each card marks the task as done. The card is visually distinguished (muted title, green indicator) and moved to the bottom of the list.
- **Late detection** — any pending task with a due date in the past is automatically flagged as late on load. Late cards display a red status indicator.
- **Quick-add dialog** — `Ctrl+N` or the floating `+` button opens a minimal dialog: title (required), description (optional), due date (optional), and scope selector. The dialog pre-selects the currently active scope.
- **Right-click context menu** — on any card: Edit, Mark Done, Move to Scope (submenu), and Delete.
- **Persistent local storage** — all data is stored in `~/.local/share/taskman/tasks.db`. The database is created automatically on first launch; no setup step is required.
- **XDG compliance** — data directory follows the XDG Base Directory Specification. The application respects `$XDG_DATA_HOME` if set.
- **Qt stylesheet theming** — visual appearance is controlled by a `style.qss` file loaded at runtime, making it easy to customise colours and fonts without recompiling.

### Explicitly out of scope for v0.1.0

The following are deliberate exclusions from the first prototype, not forgotten features:

- No recurring tasks
- No subtasks or task hierarchy
- No tags or labels
- No attachments
- No import/export
- No cloud sync
- No notifications or reminders
- No multi-window support
- No undo/redo beyond the current edit session

---

## Screenshots

> Screenshots will be added once the first prototype build is complete.

---

## Architecture

taskman is structured in four layers that have strict dependency rules: upper layers may depend on lower layers, but lower layers must never depend on upper ones.

```
┌─────────────────────────────────────────────────────────┐
│                     GUI Layer                           │
│          Qt6 Widgets — MainWindow, TaskCard,            │
│          FilterBar, NewTaskDialog                       │
└────────────────────────┬────────────────────────────────┘
                         │ uses
┌────────────────────────▼────────────────────────────────┐
│                    Core Layer                           │
│          DateHelper — scope-to-date resolution          │
│          (pure C++, no Qt dependency)                   │
└────────────────────────┬────────────────────────────────┘
                         │ uses
┌────────────────────────▼────────────────────────────────┐
│                  Repository Layer                       │
│          TaskRepository — all SQL queries               │
│          Database — connection, schema init             │
└────────────────────────┬────────────────────────────────┘
                         │ uses
┌────────────────────────▼────────────────────────────────┐
│                  Storage Layer                          │
│          SQLite via Qt SQL driver                       │
│          ~/.local/share/taskman/tasks.db                │
└─────────────────────────────────────────────────────────┘
```

### Layer responsibilities

**GUI layer** — all Qt widget code lives here. This layer is allowed to include Qt headers freely. It calls into the Core layer for date logic and the Repository layer for data access. It never constructs SQL strings directly.

**Core layer** — contains `DateHelper`, which resolves abstract scopes (`today`, `week`, `month`, `year`, `someday`) to concrete `QDate` ranges. This class has no Qt GUI dependency (only `QDate` from `QtCore`), making it testable independently of the display. This is also where late-detection logic lives: given a task's due date and the current date, this layer determines whether the task is pending, late, or done.

**Repository layer** — `TaskRepository` owns all SQL queries. It receives and returns `Task` model objects, hiding the database structure from the rest of the application. `Database` owns the `QSqlDatabase` connection and runs `CREATE TABLE IF NOT EXISTS` on startup. No raw SQL ever leaks past this layer.

**Storage layer** — the SQLite file on disk, managed entirely by Qt's SQL module. No direct SQLite C API calls anywhere in the codebase; everything goes through `QSqlQuery` and `QSqlDatabase`.

---

## Project Structure

```
taskman/
│
├── CMakeLists.txt                  # Top-level CMake configuration
├── vcpkg.json                      # vcpkg manifest (single dependency: qtbase)
├── vcpkg-configuration.json        # vcpkg baseline (auto-generated)
│
├── src/
│   ├── main.cpp                    # Entry point: QApplication init, MainWindow show
│   │
│   ├── model/
│   │   └── Task.h                  # Task struct — plain data, no Qt/SQL dependency
│   │
│   ├── db/
│   │   ├── Database.h              # Singleton wrapper around QSqlDatabase
│   │   ├── Database.cpp
│   │   ├── TaskRepository.h        # CRUD interface for Task objects
│   │   └── TaskRepository.cpp      # All SQL query implementations
│   │
│   ├── core/
│   │   ├── DateHelper.h            # Scope → QDate range, late detection
│   │   └── DateHelper.cpp
│   │
│   └── ui/
│       ├── MainWindow.h            # Main application window
│       ├── MainWindow.cpp
│       ├── TaskCard.h              # Individual task card widget
│       ├── TaskCard.cpp
│       ├── NewTaskDialog.h         # Quick-add dialog
│       └── NewTaskDialog.cpp
│
└── resources/
    └── style.qss                   # Qt stylesheet for visual theming
```

### File-by-file description

#### `src/model/Task.h`

A plain C++ struct with no inheritance and no Qt dependency. Every other layer uses this type to pass task data around. Keeping it dependency-free means the Core layer can use it without pulling in Qt GUI headers.

```cpp
#pragma once
#include <string>
#include <optional>

enum class Scope { Today, Week, Month, Year, Someday };
enum class Status { Pending, Done, Late };

struct Task {
    int         id          = 0;
    std::string title;
    std::string description;
    Scope       scope       = Scope::Today;
    std::string due_date;       // ISO-8601: "YYYY-MM-DD", empty if not set
    Status      status      = Status::Pending;
    std::string created_at;     // ISO-8601 datetime
    std::string updated_at;     // ISO-8601 datetime
};
```

#### `src/db/Database.h` / `.cpp`

Manages the single application-wide `QSqlDatabase` connection. Responsible for:

- Resolving the XDG data path (`$XDG_DATA_HOME/taskman/` or `~/.local/share/taskman/`)
- Creating the directory if it does not exist
- Opening the SQLite connection
- Running the schema initialisation query on first launch

`Database::init()` is called once from `main.cpp` before any repository is constructed. It returns `false` and logs an error if the database cannot be opened, which causes the application to display a fatal error dialog and exit.

#### `src/db/TaskRepository.h` / `.cpp`

All SQL lives here and nowhere else. The public interface for v0.1.0:

```cpp
class TaskRepository {
public:
    // Returns all tasks for the given scope.
    // Late status is resolved in memory: any pending task
    // with due_date < today is returned with Status::Late.
    std::vector<Task> getByScope(Scope scope);

    // Inserts a new task and sets task.id to the new row's ROWID.
    // Returns true on success.
    bool create(Task& task);

    // Updates title, description, scope, due_date, status, and updated_at.
    // Returns true on success.
    bool update(const Task& task);

    // Deletes the task with the given id.
    // Returns true on success.
    bool remove(int id);

    // Sets status = 'done' and updated_at = now for the given id.
    // Equivalent to update() but avoids a full object round-trip.
    bool markDone(int id);
};
```

Each method opens a `QSqlQuery`, binds parameters with named placeholders (`:param`), executes, and returns the result. No string concatenation is used in query construction anywhere — all user-supplied values are bound parameters, preventing SQL injection even though the database is local.

#### `src/core/DateHelper.h` / `.cpp`

Pure date logic. Depends only on `<QDate>` from `QtCore`.

```cpp
struct DateRange {
    QDate from;
    QDate to;
};

class DateHelper {
public:
    // Returns the [from, to] date range for the given scope relative to today.
    // Someday has no date range (returns nullopt).
    static std::optional<DateRange> rangeForScope(Scope scope);

    // Returns true if a pending task with this due_date string is late.
    // due_date must be ISO-8601. Returns false if due_date is empty.
    static bool isLate(const std::string& due_date);

    // Converts a Scope enum value to its display string.
    static QString scopeLabel(Scope scope);

    // Returns the ISO-8601 string for today's date.
    static std::string today();

    // Returns the ISO-8601 string for the current datetime.
    static std::string now();
};
```

`rangeForScope(Scope::Week)` returns Monday of the current ISO week through Sunday of the same week. `rangeForScope(Scope::Month)` returns the first and last day of the current calendar month. `rangeForScope(Scope::Today)` returns `{today, today}`. `rangeForScope(Scope::Someday)` returns `std::nullopt` — the repository handles this case by omitting the date filter entirely.

#### `src/ui/MainWindow.h` / `.cpp`

The top-level `QMainWindow` subclass. Layout:

- Left sidebar (`QFrame`, fixed width ~180px): five scope buttons as `QPushButton` or `QToolButton` items in a `QVBoxLayout`. The active scope button is highlighted via a CSS class.
- Central area: a `QScrollArea` wrapping a `QWidget` with a `QVBoxLayout` that holds the `TaskCard` widgets.
- Floating `+` button (a `QPushButton` anchored to the bottom-right of the central area via absolute positioning or a stacked layout) that opens `NewTaskDialog`.

`MainWindow` owns a `TaskRepository` instance. When the active scope changes, it calls `repository.getByScope(scope)`, clears the central widget's layout, and constructs a new `TaskCard` for each returned task. This full-reload strategy is simple and correct for v0.1.0; incremental updates are a future optimisation.

Signals connected in `MainWindow`:
- Each `TaskCard::doneToggled(int id)` → `repository.markDone(id)` → reload
- Each `TaskCard::titleChanged(int id, QString)` → `repository.update(...)` → reload
- Each `TaskCard::deleteRequested(int id)` → `repository.remove(id)` → reload
- Each `TaskCard::scopeChangeRequested(int id, Scope)` → `repository.update(...)` → reload
- `NewTaskDialog::taskCreated(Task)` → `repository.create(...)` → reload

#### `src/ui/TaskCard.h` / `.cpp`

A `QFrame` subclass representing a single task. Visual layout (all inside a `QHBoxLayout`):

```
[ status dot ] [ title (QLabel / QLineEdit) ] [ due date label ] [ ✓ checkbox ]
```

The status dot is a small `QLabel` with a fixed size and a circular `border-radius` set in QSS. Its `objectName` is set to `"dot-pending"`, `"dot-late"`, or `"dot-done"` so the stylesheet can colour it without any runtime colour logic in C++.

Double-clicking the title `QLabel` hides it and shows a `QLineEdit` in its place with the same text. Pressing Enter, Escape (reverts), or focus-out (saves) on the `QLineEdit` hides it and shows the label again, emitting `titleChanged` if the value actually changed.

The checkbox is a standard `QCheckBox` with no text. Its `stateChanged` signal is connected to an internal slot that emits `doneToggled(id)`.

Right-click on the card shows a `QMenu` with actions: Edit (focuses the inline editor), Mark Done, Move to → (submenu with scope options), and Delete. Each action emits the appropriate signal.

#### `src/ui/NewTaskDialog.h` / `.cpp`

A `QDialog` with `Qt::Dialog` window flags. Contains:

- `QLineEdit` for title (required — OK button is disabled while empty)
- `QTextEdit` for description (optional, 3 lines tall)
- `QDateEdit` for due date (optional — a `QCheckBox` labelled "Set due date" toggles it enabled/disabled)
- `QComboBox` for scope (pre-populated with all five scopes, pre-selected to the currently active scope passed in via constructor)
- Standard OK / Cancel buttons via `QDialogButtonBox`

On accept, constructs a `Task` from the field values, fills `created_at` and `updated_at` via `DateHelper::now()`, and emits `taskCreated(Task)`.

#### `resources/style.qss`

A Qt stylesheet file loaded at application startup via `QFile` + `QApplication::setStyleSheet()`. Defines visual properties for:

- `MainWindow` background and base font
- Sidebar scope buttons (normal, hover, active/checked states)
- `TaskCard` frame (border, border-radius, padding, hover highlight)
- Status dot colours by object name (`#dot-pending`, `#dot-late`, `#dot-done`)
- `NewTaskDialog` inputs

The stylesheet uses a restrained palette: near-white background, dark text, a single accent colour for the active scope button and the done status dot, and red for the late dot.

---

## Data Model

### Schema

```sql
CREATE TABLE IF NOT EXISTS tasks (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    title       TEXT    NOT NULL,
    description TEXT    NOT NULL DEFAULT '',
    scope       TEXT    NOT NULL,
    due_date    TEXT    NOT NULL DEFAULT '',
    status      TEXT    NOT NULL DEFAULT 'pending',
    created_at  TEXT    NOT NULL,
    updated_at  TEXT    NOT NULL
);
```

### Field details

| Field | Type | Constraints | Notes |
|---|---|---|---|
| `id` | INTEGER | PK, AUTOINCREMENT | Internal row identifier |
| `title` | TEXT | NOT NULL | User-visible task name, max unconstrained in DB but UI limits to 200 chars |
| `description` | TEXT | NOT NULL DEFAULT '' | Optional body text, stored as-is |
| `scope` | TEXT | NOT NULL | One of: `today`, `week`, `month`, `year`, `someday` |
| `due_date` | TEXT | NOT NULL DEFAULT '' | ISO-8601 date string (`YYYY-MM-DD`), empty string means no due date |
| `status` | TEXT | NOT NULL DEFAULT 'pending' | One of: `pending`, `done`, `late` |
| `created_at` | TEXT | NOT NULL | ISO-8601 datetime of creation |
| `updated_at` | TEXT | NOT NULL | ISO-8601 datetime of last modification |

### Status lifecycle

```
              created
                 │
                 ▼
            [ pending ] ──── due_date < today ────► [ late ]
                 │                                      │
                 └──────────── mark done ───────────────┘
                                   │
                                   ▼
                               [ done ]
```

`late` is a derived state: at load time, any task with `status = 'pending'` and a non-empty `due_date` that is strictly before today is presented as late. In v0.1.0 the `late` status is resolved in memory only — the database row retains `status = 'pending'` until the user explicitly marks it done. A future version may write `late` back to the database to allow filtering.

### Scope semantics

| Scope | Date range (relative to today T) |
|---|---|
| `today` | T to T |
| `week` | Monday of T's ISO week to Sunday of T's ISO week |
| `month` | First day of T's calendar month to last day of T's calendar month |
| `year` | January 1 of T's year to December 31 of T's year |
| `someday` | No date constraint; all tasks with `scope = 'someday'` |

A task's scope is a label the user assigns, not derived from its due date. A task scoped to `month` with a due date of tomorrow still belongs to the Month board.

---

## Building from Source

### Prerequisites

| Tool | Minimum version | Notes |
|---|---|---|
| CMake | 3.25 | Required for `FetchContent` and vcpkg integration |
| vcpkg | any recent | Must be bootstrapped and `VCPKG_ROOT` set |
| Clang or GCC | Clang 15+ / GCC 12+ | C++17 required |
| Ninja | any | Recommended generator; `make` also works |
| pkg-config | any | Required by some Qt find scripts |

vcpkg must be available and bootstrapped. If you have not done this yet:

```bash
git clone https://github.com/microsoft/vcpkg.git ~/vcpkg
~/vcpkg/bootstrap-vcpkg.sh
export VCPKG_ROOT=~/vcpkg
```

Add the `export` line to your `.bashrc` or `.zshrc` to make it permanent.

### Clone and configure

```bash
git clone https://github.com/your-username/taskman.git
cd taskman

cmake -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake \
  -DCMAKE_CXX_COMPILER=clang++
```

vcpkg will automatically read `vcpkg.json` and install `qtbase` on the first configure. This takes several minutes on a first run and nothing thereafter (the installed packages are cached in `~/.vcpkg` or in `$VCPKG_ROOT/installed`).

### Build

```bash
cmake --build build --parallel
```

The compiled binary is at `build/taskman`.

### Debug build

```bash
cmake -B build-debug -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_EXPORT_COMPILE_COMMANDS=ON

cmake --build build-debug --parallel
```

`compile_commands.json` is emitted to `build-debug/` and can be symlinked to the project root for clangd:

```bash
ln -s build-debug/compile_commands.json compile_commands.json
```

### `vcpkg.json`

```json
{
  "name": "taskman",
  "version": "0.1.0",
  "dependencies": [
    "qtbase"
  ]
}
```

### `CMakeLists.txt` (minimal)

```cmake
cmake_minimum_required(VERSION 3.25)
project(taskman VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

add_executable(taskman
    src/main.cpp
    src/model/Task.h
    src/db/Database.h      src/db/Database.cpp
    src/db/TaskRepository.h src/db/TaskRepository.cpp
    src/core/DateHelper.h  src/core/DateHelper.cpp
    src/ui/MainWindow.h    src/ui/MainWindow.cpp
    src/ui/TaskCard.h      src/ui/TaskCard.cpp
    src/ui/NewTaskDialog.h src/ui/NewTaskDialog.cpp
)

target_link_libraries(taskman PRIVATE Qt6::Widgets Qt6::Sql)

target_include_directories(taskman PRIVATE src)
```

---

## Running taskman

After building:

```bash
./build/taskman
```

On first launch, the application creates `~/.local/share/taskman/` and initialises `tasks.db` with the schema. No configuration step is required.

The stylesheet is loaded from `resources/style.qss` relative to the working directory. To ensure it is found regardless of where you invoke the binary, either run from the project root or install the binary (see below).

### Optional install

```bash
cmake --install build --prefix ~/.local
```

This installs the binary to `~/.local/bin/taskman` and the stylesheet to `~/.local/share/taskman/style.qss`. Add `~/.local/bin` to your `$PATH` if it is not already.

---

## Usage Guide

### Navigating scopes

The left sidebar contains five scope buttons. Clicking any button loads all tasks belonging to that scope. The active scope is visually highlighted. Late tasks (pending tasks with a past due date) are shown with a red status indicator regardless of which scope they belong to.

### Creating a task

Press `Ctrl+N` or click the `+` button in the bottom-right corner of the main window. The New Task dialog opens with the current scope pre-selected. Fill in at minimum a title and press Enter or click OK. The task appears immediately at the top of the current board.

To set a due date, check "Set due date" and use the date picker. The due date is informational — it does not move the task between scopes, but it enables late detection.

### Editing a task

Double-click the task title directly on the card to enter inline editing mode. The title becomes a text field. Press Enter to save, or Escape to cancel and restore the original text.

For description and other fields, right-click the card and select Edit, which opens the same dialog as New Task but pre-populated with the task's current values.

### Completing a task

Click the checkbox on the right side of the card. The task is immediately marked done, its status indicator turns green, and it moves to the bottom of the list. Done tasks remain visible in their scope board for the session. A future version will offer a toggle to hide completed tasks.

### Deleting a task

Right-click the card and select Delete. There is no confirmation dialog in v0.1.0 — deletion is immediate and permanent.

### Moving a task to a different scope

Right-click the card, hover over Move to, and select the target scope from the submenu. The task disappears from the current board immediately (since it no longer belongs to the active scope) and will appear on the target board when you navigate to it.

### Late tasks

Any pending task whose due date is earlier than today is displayed with a red status dot and the text "Late" next to the date. Late detection runs every time a scope is loaded. There is no separate "Late" board in v0.1.0 — late tasks appear in their assigned scope board.

---

## Configuration

In v0.1.0, configuration is limited to the Qt stylesheet. There is no configuration file.

### Customising the stylesheet

Edit `resources/style.qss` before building, or replace the installed copy at `~/.local/share/taskman/style.qss` at runtime (the file is re-read on launch, not embedded in the binary).

The stylesheet exposes the following named selectors you are expected to customise:

| Selector | What it styles |
|---|---|
| `QMainWindow` | Application background colour |
| `#sidebar` | Left sidebar panel |
| `#sidebar QPushButton` | All scope buttons |
| `#sidebar QPushButton:checked` | Active scope button |
| `TaskCard` | Task card frame |
| `TaskCard:hover` | Card hover highlight |
| `#dot-pending` | Pending status indicator dot |
| `#dot-late` | Late status indicator dot |
| `#dot-done` | Done status indicator dot |
| `NewTaskDialog QLineEdit` | Title input in the add dialog |
| `NewTaskDialog QTextEdit` | Description input in the add dialog |

---

## Keyboard Shortcuts

| Shortcut | Action |
|---|---|
| `Ctrl+N` | Open New Task dialog |
| `1` | Switch to Today scope |
| `2` | Switch to This Week scope |
| `3` | Switch to This Month scope |
| `4` | Switch to This Year scope |
| `5` | Switch to Someday scope |
| `Enter` (on card title editor) | Save inline title edit |
| `Escape` (on card title editor) | Cancel inline title edit |
| `Ctrl+Q` | Quit |

---

## Development Guide

### Code style

- C++17. No exceptions (disabled via `-fno-exceptions` in the release build). No RTTI beyond what Qt requires.
- `#pragma once` for all header guards.
- `std::string` for data model strings (passed to/from SQL). `QString` for all UI strings. Conversion happens at the repository boundary.
- Snake_case for member variables, camelCase for methods, PascalCase for types.
- No raw owning pointers. Qt parent-child ownership handles widget lifetimes. `std::unique_ptr` for non-widget heap objects.
- All SQL parameters bound via named placeholders. No string concatenation in queries.

### Adding a new field to Task

1. Add the field to the `Task` struct in `model/Task.h`.
2. Add the column to the `CREATE TABLE` statement in `Database.cpp`. Add a separate `ALTER TABLE` migration path for existing databases (check `PRAGMA user_version`).
3. Update `TaskRepository::create`, `::update`, and the result mapping in `::getByScope`.
4. Update `NewTaskDialog` to include the new field in the UI.
5. Update `TaskCard` if the field should be visible on the card.

### Adding a new scope

1. Add the value to the `Scope` enum in `model/Task.h`.
2. Add the scope string constant and date range logic to `DateHelper`.
3. Add a new sidebar button in `MainWindow`.
4. The repository query is generic — it filters by the scope string, so no SQL change is needed.

### Running with AddressSanitizer

```bash
cmake -B build-asan -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_TOOLCHAIN_FILE=$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake \
  -DCMAKE_CXX_COMPILER=clang++ \
  -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined"

cmake --build build-asan --parallel
./build-asan/taskman
```

### Database inspection

The SQLite database can be inspected directly at any time using the `sqlite3` CLI:

```bash
sqlite3 ~/.local/share/taskman/tasks.db

sqlite> .schema
sqlite> SELECT id, title, scope, status, due_date FROM tasks;
sqlite> .quit
```

This is useful for debugging repository queries and verifying that data is written correctly.

---

## Roadmap

### v0.2.0

- Undo last action (`Ctrl+Z`) for delete and status changes
- Filter toggle to hide/show completed tasks within a scope
- Task count badge on each sidebar scope button
- Keyboard navigation between cards (arrow keys, Enter to open editor)

### v0.3.0

- Tags: free-form labels stored in a `task_tags` join table
- Tag filter bar above the card list
- "Late" virtual scope in the sidebar showing all overdue tasks regardless of their assigned scope

### v0.4.0

- Drag-and-drop to reorder cards within a scope
- Drag-and-drop to move a card to a different scope via the sidebar

### v1.0.0

- System tray icon with task count for today's pending tasks
- Import from plain text (one task per line)
- Export to Markdown
- Configurable first day of week (Monday vs Sunday)
- Optional compact card density setting

---

## Contributing

taskman is a personal tool at this stage. If you are using it and have a bug fix or a small, focused improvement that does not conflict with the explicit out-of-scope list above, open an issue describing the change before sending a pull request.

Code contributions must:

- Compile cleanly with `-Wall -Wextra -Wpedantic` and no warnings suppressed
- Follow the code style described in the Development Guide
- Not introduce new vcpkg dependencies without prior discussion
- Not add features listed under "Explicitly out of scope for v0.1.0" without a discussion issue

---

## License

MIT License. See `LICENSE` for the full text.

## Requisites

# XCB and X11 dev headers (required for Qt to build the xcb platform plugin)
sudo apt-get install '^libxcb.*-dev' libx11-xcb-dev libglu1-mesa-dev \
  libxrender-dev libxi-dev libxkbcommon-dev libxkbcommon-x11-dev libegl1-mesa-dev

# System Qt6 (shared build, plugins work out of the box)
sudo apt-get install qt6-base-dev libqt6sql6-sqlite

cmake_minimum_required(VERSION 3.25)
project(taskman VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

add_executable(taskman
    src/main.cpp
    src/model/Task.h
    src/db/Database.h      src/db/Database.cpp
    src/db/TaskRepository.h src/db/TaskRepository.cpp
    src/core/DateHelper.h  src/core/DateHelper.cpp
    src/ui/MainWindow.h    src/ui/MainWindow.cpp
    src/ui/TaskCard.h      src/ui/TaskCard.cpp
    src/ui/NewTaskDialog.h src/ui/NewTaskDialog.cpp
)

target_link_libraries(taskman PRIVATE Qt6::Widgets Qt6::Sql)
target_include_directories(taskman PRIVATE src)

{
  "name": "taskman",
  "version": "0.1.0",
  "dependencies": []
}

# Configure — no vcpkg toolchain, use system Qt
cmake -B build -G Ninja

# Build with 2 cores
cmake --build build -j2

# Run
./build/taskman
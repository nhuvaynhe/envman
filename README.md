# envman

A command-line tool to **add**, **edit**, **delete**, and **view** user environment variables — with persistent storage via the Windows registry.

For more information, run ``` envman help ```.
For REPL mode, run ``` envman ```
> Designed for Windows systems (uses the Windows Registry APIs)

---

## Features

- Add or update user environment variables
- Delete variables by name or index
- Print environment values
- Edit variables by key or index
- Store and manage a persistent list of variable keys
- Supports interactive key list via index
- Registry-backed — changes are permanent (like `setx`)

---

## Build Instructions

### Dependencies

- **Windows OS**
- C compiler (e.g., MSVC, MinGW)
- [XMake](https://xmake.io)
- Optional: `ncurses` (if you add a TUI later)

### Build

```bash
xmake build envman 
```

## TODO

- [ ] **Add TUI** (Text User Interface) using `ncurses`
- [ ] **Use a more dynamic path** to store the variable list  
- [ ] **Add import/export functionality** for variable sets  
      (support formats like JSON or plain text)

# ESP CS:GO

A simple ESP (Extra Sensory Perception) cheat for Counter-Strike: Global Offensive.

## Code Skeleton

The project has a straightforward structure:

-   `dll_main.cpp`: The entry point for the DLL injection. It initializes the cheat and sets up the necessary hooks.
-   `hook.hpp`: Manages hooking into the game's rendering pipeline to draw the UI and ESP.
-   `docheat.hpp`: Contains the core cheat logic that is executed in a loop.
-   `imgui/`: The directory for the ImGui library, which is used to render the menu and visuals.
-   `help.hpp`: Contains miscellaneous helper functions.

## Runtime Loop

The cheat operates on a simple, continuous loop:

1.  **Hooking:** The `hook.hpp` intercepts the game's rendering function.
2.  **Main Loop:** Inside the hooked function, `docheat.hpp` is called once per frame.
3.  **Feature Execution:** Within `docheat.hpp`, enabled features (like ESP, Aimbot, etc.) are executed sequentially. Each feature is a "branch" that reads game data and draws visuals, supporting the main "trunk" (the game's render loop). The ImGui menu is also rendered in this step, allowing for real-time configuration.

This structure ensures that the cheat's logic is executed in sync with the game's own rendering cycle, providing smooth and efficient visuals.

## How to Add a New Feature

Adding a new feature is simple. Follow these two steps:

### 1. Add a Menu Option

Navigate to `docheat.hpp` and find the section where the ImGui menu is built. Add a new checkbox or slider for your feature. This will control whether your feature is active.

**Example:**

```cpp
// Inside the menu rendering section in docheat.hpp
ImGui::Checkbox("My New Feature", &g_options.my_new_feature_enabled);
```

### 2. Implement the Feature Logic

In the main loop within `docheat.hpp`, add a conditional block that checks if your new menu option is enabled. Place your feature's code inside this block.

**Example:**

```cpp
// Inside the main cheat loop in docheat.hpp
if (g_options.my_new_feature_enabled) {
    // Your feature's code here.
    // e.g., read entity data, calculate positions, and draw something.
}
```

This approach keeps your new feature modular and easy to toggle on or off through the menu.

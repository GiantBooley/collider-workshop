# Collider Workshop V4
Unity 2D collider generator for sprites in Getting Over It maps.
## Installation
1. Import the Unity package
## How to use
1. Select sprite objects you want to generate colliders for
2. Click the menu item `Tools > Collider Workshop > Open with selected sprites`
3. Change default settings like friction and hit sound
4. Generate colliders by pressing G, and move to the next sprite by pressing F
5. Press Ctrl+S to save or the button at the top right
6. In Unity, click the menu item `Tools > Collider Workshop > Update scene`
# Controls
## Common
| Control      | Use                      |
|--------------|--------------------------|
| D            | Prev sprite              |
| F            | Next sprite              |
| G            | Generate collider        |
| Ctrl+S       | Save                     |
| Left click   | Edit path/select polygon |
| Ctrl+Lclick  | Delete points            |
| Right click  | Split collider           |
| Middle click | Pan                      |
| Scroll       | Zoom                     |
| Space        | Only select polygons     |
Holding space lets you select polygons without accidentally clicking the path and moving points
## Rare
| Control      | Use                  |
|--------------|----------------------|
| Shift+G      | Generate rectangle   |
| Ctrl+G       | Remove colliders     |
| Right arrow  | Next polygon         |
| Left arrow   | Prev polygon         |
| C            | Center view          |

# To do
- Add table sorting by friction
- Add text to polygons
- Add multiple polygons

# Bugs
- Hand cursor staying after leaving viewport with point right on edge

# Building
1. Install GLFW and Eigen3
2. `mkdir build && cd build && cmake .. -DCMAKE_BUILD_TYPE=Release`
3. `cmake --build .`

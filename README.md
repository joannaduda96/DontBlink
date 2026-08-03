# DontBlink
A game centered around Blink, a short range teleporting mechanic.

This project was started as a group effort with some of my college friends to make our first serious video game. As with many large ambitious projects scope creep got the better of us, and what we actually completed was only a tech demo. Regardless, I'm very proud of what we accomplished. I made a 3D rendering engine with a GJK collision-detection based physics engine and a built in level-editor. The game could not only hotload shader code, but also it's own C++ code by separating the architecture into a platform and game layer. The platform layer managed asset loading and loaded game code as a DLL. Anytime the game was rebuilt the new code could be loaded on the fly without reloading assets from disk.

Our team:
* Joanna Duda - Primary architect and project manager. I wrote the engine and designed the architecture. I wrote the collision detection and physics engine. I assisted with every part of the game in some manner and managed the overall project.
* Thomas Spader - Thomas contributed to most aspects of the game, especially with tooling, working on the in game level editor, and im-gui integration for easy real time testing of the game. He was also a major asset in assisting with the architecture.
* Lucy Feldman - Lucy contributed to the physically based rendering engine the game uses to render assets.
* Tom Hightower - Tom contributed to system level aspects of the engine such as controller and keyboard input among other things.

# CG-FinalProject-BoshreAjeneh
The idea of them game :
A gun shoots at random targets ,scoring one point for each hit ,there's a time limit to hit a target
befroe it disappears and another appears , resulting in a missed score .
The number of targets increases after a certain number of point are earned ; more points mean more targets .
The player loses if he miss five or more targets .



Control Buttons :
1.Navigation buttons (Arrows or WASD).
2.Space key for shooting.
3.Enter key to restart the game.
4.ESC to quit


Build Instructions:
this project requires:
- Visual Studio 2022
- OpenGL 
- GLFW (window creation + input)
- GLEW (OpenGL function loader)
- GLM (math library)
- stb_image.h (texture loading)
- stb_easy_font.h (simple text rendering)

setting up the librarys:
1.Include Directories
-Right‑click the project → Properties.
-Go to C/C++ → General → Additional Include Directories
-Add the paths to the include folders for: GLFW , GLEW , GLM , stb.

2.Library Directories
-Go to:Linker → General → Additional Library Directories
-Add the paths to the .lib files for:GLFW , GLEW.

3. Linker Input
-Go to:Linker → Input → Additional Dependencies
-Add:glfw3.lib , glew32.lib ,opengl32.lib.

How to Build and Run the Game:
-Download the “Project1” folder.
-Make sure all required libraries are included in the project.
-Click Run (or press F5).
If everything is set up correctly, the game window will open.


  

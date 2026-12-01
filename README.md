# OpenGL State Machine Inspector

A simple OpenGL state machine inspector built in C/C++.

I originally hacked this together as an external debugging tool for a [game engine (with a game slapped on top of it)](https://www.youtube.com/watch?v=dYfu2Uuk8_8). Because of that, don't expect spotless, production-ready code, it was built to get the job done.

### This thing in action
Check out a demo of the inspector running on the default embedded scene: [Watch on YouTube](https://www.youtube.com/watch?v=U3636cKt9D8)

### Known Issues
* **FBO Crashes:** It occasionally crashes if your scene uses a large number of FBOs (still investigating why).
* **Build system as a whole:** It was made by a guy on a Discord server with AI so...
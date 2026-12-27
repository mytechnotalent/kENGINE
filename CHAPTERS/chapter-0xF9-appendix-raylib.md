# Lesson 0xF9 - Appendix: raylib

> **Before you start:** [Lesson 0xF8 - Appendix: Build and Make](chapter-0xF8-appendix-build-and-make.md)
>
> **Goal:** find every raylib function this book calls, what it does, and the lesson that explains it. By the end you will also know how a small program can read C source and answer a question that would take days by hand.
>
> **Files:** [`lessons/0xF9-appendix-raylib/`](../lessons/0xF9-appendix-raylib/)

This is a reference chapter. It adds nothing to the game. Its program is called `list`.

## What you need

- Lesson `0x00`: what raylib is
- Lesson `0xF8`: the modules `repo` and `page`, and the idea of writing a table into a chapter
- raylib 6.2, the version this book was tested with

## New words

| Word | Meaning |
| --- | --- |
| API | all functions, types and constants a library offers; short for application programming interface |
| signature | the first line of a function: what it returns, its name and its parameters |
| to scan | to read a text from start to end and pick out what you need |
| to blank | to write spaces over a part of a text, so that everything else keeps its place |
| fenced listing | code in Markdown between two lines with three backticks |
| raymath | the part of raylib with vectors and matrices, in `raymath.h` |
| rlgl | the thin layer of raylib that talks to OpenGL, in `rlgl.h` |

## Where the list comes from

A list typed by hand has mistakes on the day it is finished, and more of them every week. So a program makes it, from two sources that cannot lie:

1. **The headers.** `raylib.h`, `raymath.h` and `rlgl.h` on your disk name every function with its signature and a short comment. Here is one line of `raylib.h`:

   ```text
   RLAPI void CloseWindow(void);                               // Close window and unload OpenGL context
   ```

   `RLAPI` marks what belongs to the API. In `raymath.h` the mark is `RMAPI`.

2. **The lessons.** Every `.c` and `.h` file of every lesson shows which functions are really called.

The signatures below are therefore not copied by a person. They are the lines of the installed raylib 6.2.

## When is a name a call?

Look at this piece of code:

```c
// CloseWindow(); is not needed here
printf("DrawText(");
Color c = Fade(RED, 0.5f);
void (*draw)(void) = DrawFPS_later;
```

A search for letters finds three functions. Only one of them is called. The program works in two steps:

1. **Blank what is not code.** Comments, strings and lines that start with `#` become spaces. Line ends stay.
2. **Read word by word.** A word that is in the API and is followed by `(` is a call.

After the first step the piece above looks like this. (The strings are gone, too.)

```text

printf(           );
Color c = Fade(RED, 0.5f);
void (*draw)(void) = DrawFPS_later;
```

`Fade` counts. `DrawFPS_later` does not: the whole word must be equal, and no such function is in the API.

A function that is handed over without a call, such as `SetX(CloseWindow)`, is not counted. That is a limit you should know.

## Which lesson explains it?

The column "Lesson" follows a rule that a program can check: the first lesson that both calls the function and names it in its text outside of listings. When no lesson does, the column shows the first lesson with a call.

This finds the right place most of the time, but the program does not understand English. A chapter may name a function in passing and explain it later. "Used in" says how many lessons call the function.

## Every function the book calls

The numbers and tables between here and the next heading were written by `make refresh`. The titles are the ones from the headers.

<!-- begin functions -->
### raylib.h: Window-related functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void InitWindow(int width, int height, const char *title)` | Initialize window and OpenGL context | `0x00` | 246 |
| `void CloseWindow(void)` | Close window and unload OpenGL context | `0x00` | 246 |
| `bool WindowShouldClose(void)` | Check if application should close (KEY_ESCAPE pressed or windows close icon clicked) | `0x00` | 245 |
| `bool IsWindowReady(void)` | Check if window has been initialized successfully | `0xE0` | 25 |
| `bool IsWindowFullscreen(void)` | Check if window is currently fullscreen | `0x9A` | 47 |
| `bool IsWindowFocused(void)` | Check if window is currently focused | `0xC9` | 47 |
| `void ToggleFullscreen(void)` | Toggle window state: fullscreen/windowed, resizes monitor to match window resolution | `0x9A` | 48 |
| `void SetWindowIcon(Image image)` | Set icon for window (single image, RGBA 32bit) | `0xA5` | 15 |
| `int GetScreenWidth(void)` | Get current screen width | `0x14` | 59 |
| `int GetScreenHeight(void)` | Get current screen height | `0x14` | 59 |

### raylib.h: Cursor-related functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void HideCursor(void)` | Hide cursor | `0xA6` | 2 |
| `bool IsCursorHidden(void)` | Check if cursor is not visible | `0xC8` | 48 |
| `void EnableCursor(void)` | Enable cursor (unlock cursor) | `0xC8` | 48 |
| `void DisableCursor(void)` | Disable cursor (lock cursor) | `0x85` | 56 |

### raylib.h: Drawing-related functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void ClearBackground(Color color)` | Clear background (framebuffer) to color | `0x00` | 243 |
| `void BeginDrawing(void)` | Begin canvas (framebuffer) drawing | `0x00` | 245 |
| `void EndDrawing(void)` | End canvas (framebuffer) drawing and swap buffers (double buffering) | `0x00` | 245 |
| `void BeginMode3D(Camera3D camera)` | Begin 3D mode with custom camera (3D) | `0x1D` | 76 |
| `void EndMode3D(void)` | End 3D mode and returns to default 2D orthographic mode | `0x1D` | 76 |
| `void BeginTextureMode(RenderTexture2D target)` | Begin drawing to render texture | `0x25` | 30 |
| `void EndTextureMode(void)` | End drawing to render texture | `0x25` | 30 |
| `void BeginShaderMode(Shader shader)` | Begin custom shader drawing | `0x2D` | 5 |
| `void EndShaderMode(void)` | End custom shader drawing (use default shader) | `0x2D` | 5 |
| `void BeginBlendMode(int mode)` | Begin blending mode (alpha, additive, multiplied, subtract, custom) | `0x4B` | 1 |
| `void EndBlendMode(void)` | End blending mode (reset to default: alpha blending) | `0x4B` | 1 |

### raylib.h: Shader management functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Shader LoadShaderFromMemory(const char *vsCode, const char *fsCode)` | Load shader from code strings and bind default locations | `0x2D` | 5 |
| `int GetShaderLocation(Shader shader, const char *uniformName)` | Get shader uniform location | `0x2D` | 4 |
| `void SetShaderValue(Shader shader, int locIndex, const void *value, int uniformType)` | Set shader uniform value | `0x2D` | 3 |
| `void SetShaderValueV(Shader shader, int locIndex, const void *value, int uniformType, int count)` | Set shader uniform value vector | `0x70` | 1 |
| `void UnloadShader(Shader shader)` | Unload shader from GPU memory (VRAM) | `0x2D` | 5 |

### raylib.h: Screen-space-related functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Vector2 GetWorldToScreen(Vector3 position, Camera camera)` | Get screen space position for a 3d world space position | `0x28` | 1 |

### raylib.h: Timing-related functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void SetTargetFPS(int fps)` | Set target FPS (maximum) | `0x00` | 195 |
| `float GetFrameTime(void)` | Get time in seconds for last frame drawn (delta time) | `0x02` | 168 |
| `double GetTime(void)` | Get elapsed time in seconds since InitWindow() | `0x18` | 5 |
| `int GetFPS(void)` | Get current FPS | `0x08` | 2 |

### raylib.h: Random values generation functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `int GetRandomValue(int min, int max)` | Get a random value between min and max (both included) | `0x37` | 19 |

### raylib.h: Misc. functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void SetConfigFlags(unsigned int flags)` | Set init configuration flags (view FLAGS) | `0xC1` | 56 |

### raylib.h: Logging system

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void SetTraceLogLevel(int logLevel)` | Set the current threshold (minimum) log level | `0xF9` | 46 |
| `void TraceLog(int logLevel, const char *text, ...)` | Show trace log messages (LOG_DEBUG, LOG_INFO, LOG_WARNING, LOG_ERROR...) | `0xE2` | 26 |

### raylib.h: Memory management, using internal allocators

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void *MemAlloc(unsigned int size)` | Internal memory allocator | `0xF9` | 4 |
| `void MemFree(void *ptr)` | Internal memory free | `0xF9` | 4 |

### raylib.h: File system management functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `unsigned char *LoadFileData(const char *fileName, int *dataSize)` | Load file data as byte array (read) | `0xB4` | 16 |
| `void UnloadFileData(unsigned char *data)` | Unload file data allocated by LoadFileData() | `0xB4` | 16 |
| `bool SaveFileData(const char *fileName, const void *data, int dataSize)` | Save data to file from byte array (write), returns true on success | `0xF0` | 9 |
| `char *LoadFileText(const char *fileName)` | Load text data from file (read), returns a '\0' terminated string | `0xF9` | 22 |
| `void UnloadFileText(char *text)` | Unload file text data allocated by LoadFileText() | `0xF9` | 22 |
| `bool SaveFileText(const char *fileName, const char *text)` | Save text data to file (write), string must be '\0' terminated, returns true on success | `0xEC` | 14 |

### raylib.h: File access custom callbacks

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `int FileCopy(const char *srcPath, const char *dstPath)` | Copy file from one path to another, dstPath created if it doesn't exist, returns 0 on success | `0xEC` | 12 |
| `bool FileExists(const char *fileName)` | Check if file exists | `0xF9` | 19 |
| `bool DirectoryExists(const char *dirPath)` | Check if directory path exists | `0xF9` | 17 |
| `bool IsFileExtension(const char *fileName, const char *ext)` | Check file extension (recommended include point: .png, .wav) | `0xF0` | 8 |
| `int GetFileLength(const char *fileName)` | Get file length in bytes (NOTE: GetFileSize() conflicts with windows.h) | `0xB3` | 27 |
| `long GetFileModTime(const char *fileName)` | Get file modification time (last write time) | `0x39` | 3 |
| `const char *GetFileName(const char *filePath)` | Get pointer to filename for a path string | `0xB4` | 16 |
| `const char *GetDirectoryPath(const char *filePath)` | Get full path for a provided fileName with path (uses static string) | `0xF9` | 12 |
| `const char *GetWorkingDirectory(void)` | Get current working directory (uses static string) | `0xEA` | 14 |
| `const char *GetApplicationDirectory(void)` | Get the directory of the running application (uses static string) | `0xEC` | 12 |
| `int MakeDirectory(const char *dirPath)` | Create directories (including full path requested), returns 0 on success | `0xEC` | 16 |
| `int ChangeDirectory(const char *dirPath)` | Change working directory, returns 0 on success | `0xEA` | 14 |
| `FilePathList LoadDirectoryFiles(const char *dirPath)` | Load directory filepaths, files and directories, no subdirs scan | `0xF9` | 12 |
| `FilePathList LoadDirectoryFilesEx(const char *basePath, const char *filter, bool scanSubdirs)` | Load directory filepaths with extension filtering and subdir scan; some filters available: '*.*','FILES*','DIRS*' | `0xDB` | 28 |
| `void UnloadDirectoryFiles(FilePathList files)` | Unload filepaths | `0xF9` | 28 |

### raylib.h: Compression/Encoding functionality

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `unsigned int *ComputeSHA256(const unsigned char *data, int dataSize)` | Compute SHA256 hash code, returns static int[8] (32 bytes) | `0xEE` | 10 |

### raylib.h: Input-related functions: keyboard

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `bool IsKeyPressed(int key)` | Check if key has been pressed once | `0x01` | 190 |
| `bool IsKeyPressedRepeat(int key)` | Check if key has been pressed again | `0xF3` | 5 |
| `bool IsKeyDown(int key)` | Check if key is being pressed | `0x01` | 124 |
| `int GetKeyPressed(void)` | Get key pressed (keycode), call it multiple times for keys queued, returns 0 when the queue is empty | `0xCB` | 47 |
| `int GetCharPressed(void)` | Get char pressed (unicode), call it multiple times for chars queued, returns 0 when the queue is empty | `0x06` | 4 |
| `const char *GetKeyName(int key)` | Get name of a QWERTY key on the current keyboard layout (eg returns string 'q' for KEY_A on an AZERTY keyboard) | `0x0A` | 1 |
| `void SetExitKey(int key)` | Set a custom key to exit program (default is ESC) | `0xC9` | 47 |

### raylib.h: Input-related functions: gamepads

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `bool IsGamepadAvailable(int gamepad)` | Check if gamepad is available | `0x2F` | 2 |
| `const char *GetGamepadName(int gamepad)` | Get gamepad internal name id | `0x2F` | 1 |
| `bool IsGamepadButtonDown(int gamepad, int button)` | Check if gamepad button is being pressed | `0x2F` | 1 |
| `float GetGamepadAxisMovement(int gamepad, int axis)` | Get movement value for a gamepad axis | `0x7A` | 2 |

### raylib.h: Input-related functions: mouse

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `bool IsMouseButtonPressed(int button)` | Check if mouse button has been pressed once | `0x03` | 5 |
| `bool IsMouseButtonDown(int button)` | Check if mouse button is being pressed | `0x01` | 62 |
| `int GetMouseX(void)` | Get mouse position X | `0xA7` | 1 |
| `int GetMouseY(void)` | Get mouse position Y | `0xA7` | 1 |
| `Vector2 GetMousePosition(void)` | Get mouse position XY | `0x01` | 23 |
| `Vector2 GetMouseDelta(void)` | Get mouse delta between frames | `0x85` | 57 |
| `float GetMouseWheelMove(void)` | Get mouse wheel movement for X or Y, whichever is larger | `0x26` | 5 |

### raylib.h: Basic shapes drawing functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void DrawPixel(int posX, int posY, Color color)` | Draw a pixel using geometry [Can be slow, use with care] | `0x4F` | 1 |
| `void DrawLine(int startPosX, int startPosY, int endPosX, int endPosY, Color color)` | Draw a line | `0x0E` | 17 |
| `void DrawLineV(Vector2 startPos, Vector2 endPos, Color color)` | Draw a line (using gl lines) | `0x0C` | 9 |
| `void DrawLineEx(Vector2 startPos, Vector2 endPos, float thick, Color color)` | Draw a line (using triangles/quads) | `0x7D` | 16 |
| `void DrawTriangle(Vector2 v1, Vector2 v2, Vector2 v3, Color color)` | Draw a color-filled triangle, counter-clockwise vertex order | `0x01` | 3 |
| `void DrawRectangle(int posX, int posY, int width, int height, Color color)` | Draw a color-filled rectangle | `0x01` | 139 |
| `void DrawRectangleV(Vector2 position, Vector2 size, Color color)` | Draw a color-filled rectangle (Vector version) | `0x34` | 10 |
| `void DrawRectangleRec(Rectangle rec, Color color)` | Draw a color-filled rectangle | `0x01` | 71 |
| `void DrawRectangleGradientV(int posX, int posY, int width, int height, Color top, Color bottom)` | Draw a vertical-gradient-filled rectangle | `0x5E` | 1 |
| `void DrawRectangleLines(int posX, int posY, int width, int height, Color color)` | Draw rectangle outline | `0x01` | 30 |
| `void DrawRectangleLinesEx(Rectangle rec, float thick, Color color)` | Draw rectangle outline with line thickness | `0x01` | 74 |
| `void DrawPoly(Vector2 center, int sides, float radius, float rotation, Color color)` | Draw a polygon of n sides | `0x8F` | 6 |
| `void DrawCircle(int centerX, int centerY, float radius, Color color)` | Draw a color-filled circle | `0x01` | 31 |
| `void DrawCircleV(Vector2 center, float radius, Color color)` | Draw a color-filled circle (Vector version) | `0x7D` | 44 |
| `void DrawCircleLines(int centerX, int centerY, float radius, Color color)` | Draw circle outline | `0x7D` | 26 |

### raylib.h: Basic shapes collision detection functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `bool CheckCollisionPointRec(Vector2 point, Rectangle rec)` | Check if point is inside rectangle | `0x27` | 4 |
| `bool CheckCollisionLines(Vector2 startPos1, Vector2 endPos1, Vector2 startPos2, Vector2 endPos2, Vector2 *collisionPoint)` | Check the collision between two lines defined by two points each, returns collision point by reference | `0xC0` | 57 |

### raylib.h: Image loading functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Image LoadImage(const char *fileName)` | Load image from file into CPU memory (RAM) | `0xE1` | 31 |
| `Image LoadImageFromTexture(Texture2D texture)` | Load image from GPU texture data | `0xE0` | 24 |
| `bool IsImageValid(Image image)` | Check if an image is valid (data and parameters) | `0xEA` | 14 |
| `void UnloadImage(Image image)` | Unload image from CPU memory (RAM) | `0x07` | 57 |
| `bool ExportImage(Image image, const char *fileName)` | Export image data to file, returns true on success | `0xA5` | 10 |

### raylib.h: Image generation functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Image GenImageColor(int width, int height, Color color)` | Generate image: plain color | `0x07` | 30 |
| `Image GenImageChecked(int width, int height, int checksX, int checksY, Color col1, Color col2)` | Generate image: checked | `0x41` | 7 |

### raylib.h: Image manipulation functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Image ImageCopy(Image image)` | Create an image duplicate (useful for transformations) | `0x4C` | 2 |
| `void ImageFormat(Image *image, int newFormat)` | Convert image data to desired format | `0xEB` | 13 |
| `void ImageFlipVertical(Image *image)` | Flip image vertically | `0xE0` | 24 |
| `void ImageColorReplace(Image *image, Color color, Color replace)` | Modify image color: replace color | `0x5E` | 1 |
| `Color GetImageColor(Image image, int x, int y)` | Get image pixel color at (x, y) position | `0x54` | 24 |

### raylib.h: Image drawing functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void ImageDrawPixel(Image *dst, int posX, int posY, Color color)` | Draw pixel within an image | `0x54` | 12 |
| `void ImageDrawLine(Image *dst, int startPosX, int startPosY, int endPosX, int endPosY, Color color)` | Draw line within an image | `0x1F` | 2 |
| `void ImageDrawTriangle(Image *dst, Vector2 v1, Vector2 v2, Vector2 v3, Color color)` | Draw triangle within an image | `0x5E` | 1 |
| `void ImageDrawRectangle(Image *dst, int posX, int posY, int width, int height, Color color)` | Draw rectangle within an image | `0x08` | 3 |
| `void ImageDrawCircle(Image *dst, int centerX, int centerY, int radius, Color color)` | Draw a filled circle within an image | `0x1F` | 6 |

### raylib.h: Texture loading functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Texture2D LoadTexture(const char *fileName)` | Load texture from file into GPU memory (VRAM) | `0xEA` | 61 |
| `Texture2D LoadTextureFromImage(Image image)` | Load texture from image data | `0x07` | 25 |
| `RenderTexture2D LoadRenderTexture(int width, int height)` | Load texture for rendering (framebuffer) | `0x25` | 30 |
| `void UnloadTexture(Texture2D texture)` | Unload texture from GPU memory (VRAM) | `0x07` | 86 |
| `void UnloadRenderTexture(RenderTexture2D target)` | Unload render texture from GPU memory (VRAM) | `0x25` | 6 |
| `void UpdateTexture(Texture2D texture, const void *pixels)` | Update GPU texture with new data (pixels should be able to fill texture) | `0x07` | 2 |

### raylib.h: Texture configuration functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void GenTextureMipmaps(Texture2D *texture)` | Generate GPU mipmaps for a texture | `0x43` | 1 |
| `void SetTextureFilter(Texture2D texture, int filter)` | Set texture scaling filter mode | `0x07` | 60 |
| `void SetTextureWrap(Texture2D texture, int wrap)` | Set texture wrapping mode | `0x4D` | 1 |

### raylib.h: Texture drawing functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void DrawTexture(Texture2D texture, int posX, int posY, Color tint)` | Draw a Texture2D | `0x21` | 5 |
| `void DrawTextureEx(Texture2D texture, Vector2 position, float rotation, float scale, Color tint)` | Draw a Texture2D with rotation and scale | `0x06` | 14 |
| `void DrawTextureRec(Texture2D texture, Rectangle rec, Vector2 position, Color tint)` | Draw a part of a texture defined by a rectangle | `0xA2` | 4 |
| `void DrawTexturePro(Texture2D texture, Rectangle srcrec, Rectangle dstrec, Vector2 origin, float rotation, Color tint)` | Draw a part of a texture defined by a source rectangle to destination rectangle, with scaling and rotation | `0x07` | 71 |

### raylib.h: Color/pixel related functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `bool ColorIsEqual(Color col1, Color col2)` | Check if two colors are equal | `0x4A` | 5 |
| `Color Fade(Color color, float alpha)` | Get color with alpha applied, alpha goes from 0.0f to 1.0f | `0x0F` | 81 |
| `Color ColorBrightness(Color color, float factor)` | Get color with brightness correction, brightness factor goes from -1.0f to 1.0f | `0xC0` | 6 |
| `Color ColorLerp(Color color1, Color color2, float factor)` | Get color lerp interpolation between two colors, factor [0.0f..1.0f] | `0x58` | 35 |
| `int GetPixelDataSize(int width, int height, int format)` | Get pixel data size in bytes for certain format | `0xE1` | 24 |

### raylib.h: Font loading/unloading functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Font GetFontDefault(void)` | Get the default Font | `0x06` | 3 |

### raylib.h: Text drawing functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void DrawFPS(int posX, int posY)` | Draw current FPS | `0x02` | 4 |
| `void DrawText(const char *text, int posX, int posY, int fontSize, Color color)` | Draw text (using default font) | `0x00` | 244 |
| `void DrawTextEx(Font font, const char *text, Vector2 position, float fontSize, float spacing, Color tint)` | Draw text using font and additional parameters | `0x06` | 1 |

### raylib.h: Text font info functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `int MeasureText(const char *text, int fontSize)` | Measure string width for default font | `0x2A` | 60 |
| `Vector2 MeasureTextEx(Font font, const char *text, float fontSize, float spacing)` | Measure string size for Font | `0x06` | 1 |

### raylib.h: Text strings management functions (no UTF-8 strings, only byte chars)

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `int TextCopy(char *dst, const char *src)` | Copy one string to another, returns bytes copied | `0xF9` | 2 |
| `unsigned int TextLength(const char *text)` | Get text length, checks for '\0' ending | `0xF9` | 2 |
| `const char *TextFormat(const char *text, ...)` | Text formatting with variables (sprintf() style) | `0x03` | 224 |
| `const char *TextSubtext(const char *text, int position, int length)` | Get a piece of a text string | `0xC8` | 48 |

### raylib.h: Basic geometric 3D shapes drawing functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void DrawLine3D(Vector3 startPos, Vector3 endPos, Color color)` | Draw a line in 3D world space | `0x28` | 5 |
| `void DrawCube(Vector3 position, float width, float height, float length, Color color)` | Draw cube | `0x1D` | 36 |
| `void DrawCubeV(Vector3 position, Vector3 size, Color color)` | Draw cube (Vector version) | `0x28` | 5 |
| `void DrawCubeWires(Vector3 position, float width, float height, float length, Color color)` | Draw cube wires | `0x1E` | 4 |
| `void DrawCubeWiresV(Vector3 position, Vector3 size, Color color)` | Draw cube wires (Vector version) | `0x28` | 4 |
| `void DrawSphere(Vector3 centerPos, float radius, Color color)` | Draw sphere | `0x44` | 4 |
| `void DrawSphereWires(Vector3 centerPos, float radius, int rings, int slices, Color color)` | Draw sphere wires | `0x28` | 2 |
| `void DrawPlane(Vector3 centerPos, Vector2 size, Color color)` | Draw a plane XZ | `0x1E` | 2 |
| `void DrawGrid(int slices, float spacing)` | Draw a grid (centered at (0, 0, 0)) | `0x1D` | 13 |

### raylib.h: Model management functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Model LoadModelFromMesh(Mesh mesh)` | Load model from generated mesh (default material) | `0x1F` | 1 |
| `void UnloadModel(Model model)` | Unload model (including meshes) from memory (RAM and/or VRAM) | `0x1F` | 1 |

### raylib.h: Model drawing functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void DrawModel(Model model, Vector3 position, float scale, Color tint)` | Draw a model (with texture if set) | `0x1F` | 1 |
| `void DrawBillboard(Camera camera, Texture2D texture, Vector3 position, float scale, Color tint)` | Draw a billboard texture | `0x45` | 2 |
| `void DrawBillboardRec(Camera camera, Texture2D texture, Rectangle rec, Vector3 position, Vector2 size, Color tint)` | Draw a billboard texture defined by rectangle | `0x1F` | 1 |

### raylib.h: Mesh management functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void UploadMesh(Mesh *mesh, bool dynamic)` | Upload mesh vertex data in GPU and provide VAO/VBO ids | `0x40` | 26 |
| `void UpdateMeshBuffer(Mesh mesh, int index, const void *data, int dataSize, int offset)` | Update mesh vertex data in GPU for a specific buffer index | `0xE5` | 19 |
| `void UnloadMesh(Mesh mesh)` | Unload mesh data from CPU and GPU | `0x40` | 26 |
| `void DrawMesh(Mesh mesh, Material material, Matrix transform)` | Draw a 3d mesh with material and transform | `0x40` | 26 |

### raylib.h: Mesh generation functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Mesh GenMeshCube(float width, float height, float length)` | Generate cuboid mesh | `0x1F` | 1 |

### raylib.h: Material loading/unloading functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Material LoadMaterialDefault(void)` | Load default material (Supports: DIFFUSE, SPECULAR, NORMAL maps) | `0x40` | 26 |
| `void UnloadMaterial(Material material)` | Unload material from GPU memory (VRAM) | `0x40` | 26 |
| `void SetMaterialTexture(Material *material, int mapType, Texture2D texture)` | Set texture for a material map type (MATERIAL_MAP_DIFFUSE, MATERIAL_MAP_SPECULAR...) | `0x41` | 25 |

### raylib.h: Audio device management functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void InitAudioDevice(void)` | Initialize audio device and context | `0x09` | 57 |
| `void CloseAudioDevice(void)` | Close the audio device and context | `0x09` | 57 |
| `void SetMasterVolume(float volume)` | Set master volume (listener) | `0x9A` | 2 |
| `float GetMasterVolume(void)` | Get master volume (listener) | `0x09` | 1 |

### raylib.h: Wave/Sound loading/unloading functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Wave LoadWave(const char *fileName)` | Load wave data from file | `0xAD` | 17 |
| `bool IsWaveValid(Wave wave)` | Check if wave data is valid (data loaded and parameters) | `0xAD` | 17 |
| `Sound LoadSound(const char *fileName)` | Load sound from file | `0xE1` | 51 |
| `Sound LoadSoundFromWave(Wave wave)` | Load sound from wave data | `0x09` | 6 |
| `bool IsSoundValid(Sound sound)` | Check if sound is valid (data loaded and buffers initialized) | `0xAE` | 54 |
| `void UnloadWave(Wave wave)` | Unload wave data | `0xAD` | 17 |
| `void UnloadSound(Sound sound)` | Unload sound | `0x09` | 57 |

### raylib.h: Wave/Sound management functions

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void PlaySound(Sound sound)` | Play a sound | `0x09` | 57 |
| `void StopSound(Sound sound)` | Stop playing a sound | `0x1C` | 1 |
| `void SetSoundVolume(Sound sound, float volume)` | Set volume for a sound (1.0 is max level) | `0xC5` | 51 |

### raymath.h: Utils math

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `float Clamp(float value, float min, float max)` | Clamp float value | `0x01` | 125 |
| `float Lerp(float start, float end, float amount)` | Calculate linear interpolation between two floats | `0x0B` | 2 |

### raymath.h: Vector2 math

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Vector2 Vector2Add(Vector2 v1, Vector2 v2)` | Add two vectors (v1 + v2) | `0x85` | 78 |
| `Vector2 Vector2AddValue(Vector2 v, float add)` | Add vector and float value | `0x62` | 56 |
| `Vector2 Vector2Subtract(Vector2 v1, Vector2 v2)` | Subtract two vectors (v1 - v2) | `0x0C` | 72 |
| `float Vector2Length(Vector2 v)` | Calculate vector length | `0x0C` | 71 |
| `float Vector2LengthSqr(Vector2 v)` | Calculate vector square length | `0xC3` | 53 |
| `float Vector2DotProduct(Vector2 v1, Vector2 v2)` | Calculate two vectors dot product | `0x59` | 56 |
| `float Vector2Distance(Vector2 v1, Vector2 v2)` | Calculate distance between two vectors | `0x8B` | 83 |
| `Vector2 Vector2Scale(Vector2 v, float scale)` | Scale vector (multiply by value) | `0x85` | 85 |
| `Vector2 Vector2Normalize(Vector2 v)` | Normalize provided vector | `0x1E` | 70 |
| `Vector2 Vector2Lerp(Vector2 v1, Vector2 v2, float amount)` | Calculate linear interpolation between two vectors | `0x42` | 54 |
| `Vector2 Vector2Rotate(Vector2 v, float angle)` | Rotate vector by angle | `0x0C` | 64 |
| `Vector2 Vector2MoveTowards(Vector2 v, Vector2 target, float maxDistance)` | Move Vector towards target | `0x8D` | 65 |
| `Vector2 Vector2ClampValue(Vector2 v, float min, float max)` | Clamp the magnitude of the vector between two min and max values | `0xC1` | 55 |
| `int Vector2Equals(Vector2 p, Vector2 q)` | Check whether two given vectors are almost equal | `0x7C` | 9 |

### raymath.h: Vector3 math

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Vector3 Vector3Add(Vector3 v1, Vector3 v2)` | Add two vectors | `0x1D` | 80 |
| `Vector3 Vector3Subtract(Vector3 v1, Vector3 v2)` | Subtract two vectors | `0x1F` | 72 |
| `Vector3 Vector3Scale(Vector3 v, float scalar)` | Multiply vector by scalar | `0x1D` | 80 |
| `Vector3 Vector3CrossProduct(Vector3 v1, Vector3 v2)` | Calculate two vectors cross product | `0x1F` | 30 |
| `float Vector3Length(const Vector3 v)` | Calculate vector length | `0x1D` | 66 |
| `float Vector3DotProduct(Vector3 v1, Vector3 v2)` | Calculate two vectors dot product | `0x1D` | 26 |
| `float Vector3Distance(Vector3 v1, Vector3 v2)` | Calculate distance between two vectors | `0x1F` | 63 |
| `float Vector3DistanceSqr(Vector3 v1, Vector3 v2)` | Calculate square distance between two vectors | `0x45` | 4 |
| `float Vector3Angle(Vector3 v1, Vector3 v2)` | Calculate angle between two vectors | `0xDA` | 30 |
| `Vector3 Vector3Negate(Vector3 v)` | Negate provided vector (invert direction) | `0x46` | 2 |
| `Vector3 Vector3Normalize(Vector3 v)` | Normalize provided vector | `0x1F` | 63 |
| `Vector3 Vector3RotateByAxisAngle(Vector3 v, Vector3 axis, float angle)` | Rotates a vector around an axis | `0xC3` | 53 |
| `Vector3 Vector3Lerp(Vector3 v1, Vector3 v2, float amount)` | Calculate linear interpolation between two vectors | `0x44` | 57 |
| `int Vector3Equals(Vector3 p, Vector3 q)` | Check whether two given vectors are almost equal | `0xDA` | 30 |

### raymath.h: Matrix math

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `Matrix MatrixIdentity(void)` | Get identity matrix | `0x41` | 25 |
| `Matrix MatrixMultiply(Matrix left, Matrix right)` | NOTE: When multiplying matrices... the order matters! | `0x40` | 1 |
| `Matrix MatrixTranslate(float x, float y, float z)` | Get translation matrix | `0x40` | 1 |
| `Matrix MatrixRotateY(float angle)` | NOTE: Angle must be provided in radians | `0x40` | 1 |

### rlgl.h: Matrix operations

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void rlPushMatrix(void)` | Push the current matrix to stack | `0x56` | 1 |
| `void rlPopMatrix(void)` | Pop latest inserted matrix from stack | `0x56` | 1 |
| `void rlTranslatef(float x, float y, float z)` | Multiply the current matrix by a translation matrix | `0x56` | 1 |
| `void rlRotatef(float angle, float x, float y, float z)` | Multiply the current matrix by a rotation matrix | `0x56` | 1 |

### rlgl.h: Vertex level operations

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void rlBegin(int mode)` | Initialize drawing mode (how to organize vertex) | `0xC1` | 55 |
| `void rlEnd(void)` | Finish vertex providing | `0xC1` | 55 |
| `void rlVertex3f(float x, float y, float z)` | Define one vertex (position) - 3 float | `0xC1` | 55 |
| `void rlTexCoord2f(float x, float y)` | Define one vertex (texture coordinate) - 2 float | `0xC1` | 55 |
| `void rlColor4ub(unsigned char r, unsigned char g, unsigned char b, unsigned char a)` | Define one vertex (color) - 4 byte | `0xC1` | 55 |
| `void rlColor4f(float x, float y, float z, float w)` | Define one vertex (color) - 4 float | `0xC2` | 54 |

### rlgl.h: OpenGL style functions (common to 1.1, 3.3+, ES2)

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void rlEnableDepthTest(void)` | Enable depth test | `0x4E` | 2 |
| `void rlDisableDepthTest(void)` | Disable depth test | `0x4E` | 2 |
| `void rlEnableDepthMask(void)` | Enable depth write | `0x45` | 2 |
| `void rlDisableDepthMask(void)` | Disable depth write | `0x45` | 2 |
| `void rlEnableBackfaceCulling(void)` | Enable backface culling | `0x40` | 4 |
| `void rlDisableBackfaceCulling(void)` | Disable backface culling | `0x40` | 4 |
| `void rlEnableWireMode(void)` | Enable wire mode | `0x40` | 1 |
| `void rlDisableWireMode(void)` | Disable wire mode | `0x40` | 1 |

### rlgl.h: rlgl functionality

| Function | What its author says | Lesson | Used in |
| --- | --- | --- | --- |
| `void rlglInit(int width, int height)` | Initialize rlgl (buffers, shaders, textures, states) | `0xE0` | 24 |
| `void rlLoadExtensions(void *loader)` | Load OpenGL extensions (loader function required) | `0xE0` | 24 |
| `void rlDrawRenderBatchActive(void)` | Update and draw internal render batch | `0x45` | 25 |
| `void rlSetTexture(unsigned int id)` | Set current texture for render batch and check buffers limits | `0xC1` | 55 |
<!-- end functions -->

## The code

```c
// src/api.h
#ifndef API_H
#define API_H

#include <stdbool.h>

// Most functions in the three headers.
#define API_MAX 1200
// Most groups of functions.
#define GROUP_MAX 128
// Longest group name in bytes.
#define GROUP_LEN 96

/**
 * @brief One function, as written in its header
 */
typedef struct {
  char name[48];       // Name alone.
  char signature[256]; // Result, name and parameters.
  char about[200];     // The comment of its author.
  int group;           // Index into groups.
} api_row_t;

/**
 * @brief Every function of raylib.h, raymath.h and rlgl.h
 */
typedef struct {
  api_row_t rows[API_MAX];           // Functions in header order.
  int count;                         // Number of functions.
  char groups[GROUP_MAX][GROUP_LEN]; // Titles of the groups.
  int group_count;                   // Number of groups.
} api_t;

/**
 * @brief Add the functions of one header
 *
 * @param a list
 * @param file name of the header, shown in the group titles
 * @param text content of the header, changed
 * @return none
 */
void api_parse(api_t *a, const char *file, char *text);

/**
 * @brief Read the three headers
 *
 * @param a list, all zeros at the start
 * @param folder folder with the headers
 * @return false when one of them is missing
 */
bool api_read(api_t *a, const char *folder);

/**
 * @brief Find a function by its name
 *
 * @param a list
 * @param name name
 * @return index into rows, or -1
 */
int api_find(const api_t *a, const char *name);

#endif // API_H
```

```c
// src/api.c
#include "api.h"
#include "raylib.h"
#include "repo.h"
#include <stdio.h>
#include <string.h>

// Length of the words RLAPI and RMAPI with the space behind them.
#define MARK_LEN 6

/**
 * @brief What was read so far in one header
 */
typedef struct {
  const char *file;    // Name of the header.
  const char *comment; // Last comment line.
  const char *title;   // Title of a group without functions so far, or NULL.
  bool inside;         // True inside a block of comment lines.
} reader_t;

int api_find(const api_t *a, const char *name) {
  for (int i = 0; i < a->count; ++i)
    if (strcmp(a->rows[i].name, name) == 0)
      return i;
  return -1;
}

/**
 * @brief Remember a comment line that may be the title of a group
 *
 * raylib.h titles are used as they are. The other two headers write titles such
 * as "Functions Definition - Vector2 math"; every other comment there belongs
 * to a single function.
 *
 * @param r reader
 * @param line comment line
 * @return none
 */
static void note_title(reader_t *r, const char *line) {
  const char *dash = strstr(line, " - ");
  if (strcmp(r->file, "raylib.h") == 0)
    r->title = line;
  else if (dash != NULL && strstr(line, "Functions De") != NULL)
    r->title = dash + 3;
}

/**
 * @brief Start a new group when a title waits for its first function
 *
 * @param a list
 * @param r reader
 * @return none
 */
static void start_group(api_t *a, reader_t *r) {
  if (r->title == NULL || a->group_count >= GROUP_MAX)
    return;
  snprintf(a->groups[a->group_count++], GROUP_LEN, "%s: %s", r->file, r->title);
  r->title = NULL;
}

/**
 * @brief Read a comment line
 *
 * The first line of a block is a title. Lines of dashes are decoration.
 *
 * @param r reader
 * @param line line that starts with two slashes
 * @return none
 */
static void read_comment(reader_t *r, const char *line) {
  if (line[2] == '-')
    return;
  r->comment = line + 2 + strspn(line + 2, " ");
  if (!r->inside)
    note_title(r, r->comment);
  r->inside = true;
}

/**
 * @brief Copy a part of a line
 *
 * @param out destination
 * @param cap room in bytes
 * @param from first byte
 * @param to end, not included
 * @return none
 */
static void copy_part(char *out, int cap, const char *from, const char *to) {
  snprintf(out, (size_t)cap, "%.*s", (int)(to - from), from);
}

/**
 * @brief Start of the word before an opening parenthesis
 *
 * @param line line
 * @param open the parenthesis
 * @return first letter of the word
 */
static const char *word_start(const char *line, const char *open) {
  while (open > line && !strchr(" *", open[-1]))
    --open;
  return open;
}

/**
 * @brief Fill in one function
 *
 * @param f function, all zeros
 * @param line text behind RLAPI or RMAPI
 * @param open opening parenthesis of the parameters
 * @param other comment to use when the line has none
 * @return none
 */
static void fill(api_row_t *f, const char *line, const char *open,
                 const char *other) {
  const char *about = strstr(line, "// ");
  copy_part(f->name, sizeof(f->name), word_start(line, open), open);
  copy_part(f->signature, sizeof(f->signature), line, strchr(open, ')') + 1);
  snprintf(f->about, sizeof(f->about), "%s", about ? about + 3 : other);
}

/**
 * @brief Read a line that declares a function
 *
 * @param a list
 * @param r reader
 * @param line text behind RLAPI or RMAPI
 * @return none
 */
static void read_function(api_t *a, reader_t *r, const char *line) {
  const char *open = strchr(line, '(');
  if (!open || !strchr(open, ')') || a->count >= API_MAX)
    return;
  start_group(a, r);
  a->rows[a->count].group = a->group_count - 1;
  fill(&a->rows[a->count++], line, open, r->comment);
}

/**
 * @brief Read one line of a header
 *
 * @param a list
 * @param r reader
 * @param line line
 * @return none
 */
static void read_line(api_t *a, reader_t *r, const char *line) {
  bool comment = strncmp(line, "//", 2) == 0;
  if (comment)
    read_comment(r, line);
  if (strncmp(line, "RLAPI ", 6) == 0 || strncmp(line, "RMAPI ", 6) == 0)
    read_function(a, r, line + MARK_LEN);
  r->inside = comment && line[2] != '-';
}

void api_parse(api_t *a, const char *file, char *text) {
  reader_t r = {file, "", NULL, false};
  for (char *l = text_next_line(&text); l != NULL; l = text_next_line(&text))
    read_line(a, &r, l);
}

/**
 * @brief Read one header file
 *
 * @param a list
 * @param folder folder with the headers
 * @param file name of the header
 * @return false when it is missing
 */
static bool read_header(api_t *a, const char *folder, const char *file) {
  char *text = LoadFileText(TextFormat("%s/%s", folder, file));
  if (text == NULL)
    return false;
  api_parse(a, file, text);
  return UnloadFileText(text), true;
}

bool api_read(api_t *a, const char *folder) {
  return read_header(a, folder, "raylib.h") &&
         read_header(a, folder, "raymath.h") &&
         read_header(a, folder, "rlgl.h");
}
```

```c
// src/code.h
#ifndef CODE_H
#define CODE_H

#include <stdbool.h>

// Longest word kept in bytes, with its terminator.
#define WORD_LEN 64

/**
 * @brief Overwrite comments, strings and preprocessor lines with spaces
 *
 * Line ends stay, so line numbers do not change.
 *
 * @param text C source, changed
 * @return none
 */
void code_blank(char *text);

/**
 * @brief Overwrite the fenced listings of a chapter with spaces
 *
 * @param text Markdown, changed
 * @return none
 */
void prose_blank(char *text);

/**
 * @brief Copy the next name out of a text
 *
 * @param at place in the text, moved behind the name
 * @param word receives the name, cut when it is too long
 * @param call receives whether an opening parenthesis follows
 * @return false at the end of the text
 */
bool next_word(const char **at, char word[WORD_LEN], bool *call);

#endif // CODE_H
```

```c
// src/code.c
#include "code.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief End of a line, going on after a backslash
 *
 * @param p start
 * @return the line end, or the end of the text
 */
static char *line_end(char *p) {
  p += strcspn(p, "\n");
  while (p[0] == '\n' && p[-1] == '\\')
    p += 1 + strcspn(p + 1, "\n");
  return p;
}

/**
 * @brief End of a string or a character
 *
 * @param p opening quote
 * @return place after the closing quote, or the end of the line
 */
static char *quote_end(char *p) {
  char quote = *p++;
  while (*p != '\0' && *p != '\n' && *p != quote)
    p += p[0] == '\\' && p[1] != '\0' ? 2 : 1;
  return *p == quote ? p + 1 : p;
}

/**
 * @brief End of a comment with a star
 *
 * @param p opening slash
 * @return place after the comment, or the end of the text
 */
static char *star_end(char *p) {
  char *end = strstr(p + 2, "*/");
  return end ? end + 2 : p + strlen(p);
}

/**
 * @brief End of whatever is not code at a place
 *
 * @param p place
 * @return p itself when code stands there
 */
static char *skip_end(char *p) {
  if (*p == '#' || strncmp(p, "//", 2) == 0)
    return line_end(p);
  if (strncmp(p, "/*", 2) == 0)
    return star_end(p);
  return *p == '"' || *p == '\'' ? quote_end(p) : p;
}

/**
 * @brief Overwrite a stretch of text with spaces, but no line ends
 *
 * @param p start
 * @param end end, not included
 * @return end
 */
static char *wipe(char *p, char *end) {
  for (; p < end; ++p)
    *p = *p == '\n' ? '\n' : ' ';
  return end;
}

void code_blank(char *text) {
  while (*text != '\0') {
    char *end = skip_end(text);
    text = end > text ? wipe(text, end) : text + 1;
  }
}

void prose_blank(char *text) {
  bool fenced = false;
  for (char *end = text; *text != '\0'; text = end + (*end == '\n')) {
    bool fence = strncmp(text, "```", 3) == 0;
    end = text + strcspn(text, "\n"), fenced = fenced != fence;
    wipe(text, fenced || fence ? end : text);
  }
}

/**
 * @brief Whether a character may stand in a name
 *
 * @param c character
 * @return true for letters, digits and the underscore
 */
static bool in_name(char c) { return isalnum((unsigned char)c) || c == '_'; }

/**
 * @brief Length of the name or number at a place
 *
 * @param p place
 * @return length in bytes
 */
static size_t name_length(const char *p) {
  size_t n = 0;
  while (in_name(p[n]))
    ++n;
  return n;
}

bool next_word(const char **at, char word[WORD_LEN], bool *call) {
  const char *p = *at;
  while (*p != '\0' && (!in_name(*p) || isdigit((unsigned char)*p)))
    p += in_name(*p) ? name_length(p) : 1;
  int n = (int)name_length(p);
  snprintf(word, WORD_LEN, "%.*s", n, p), *at = p + n;
  return *call = p[n + (int)strspn(p + n, " \n")] == '(', n > 0;
}
```

```c
// src/calls.h
#ifndef CALLS_H
#define CALLS_H

#include "api.h"
#include "page.h"
#include <stdbool.h>

/**
 * @brief Where one function is used
 */
typedef struct {
  int lessons; // Lessons with a call.
  int first;   // First lesson with a call.
  int last;    // Last lesson counted.
  bool told;   // True when a chapter explains it.
  int teacher; // First lesson that calls it and names it in its text.
} use_t;

/**
 * @brief The functions and where they are used
 */
typedef struct {
  api_t api;           // Functions from the headers.
  use_t uses[API_MAX]; // One entry per function.
} calls_t;

/**
 * @brief Count the calls in one source file
 *
 * @param c calls
 * @param code C source, changed
 * @param lesson lesson number, never smaller than in the call before
 * @return none
 */
void calls_code(calls_t *c, char *code, int lesson);

/**
 * @brief Look for the called functions in the text of a chapter
 *
 * Call it after calls_code for every source of the same lesson.
 *
 * @param c calls
 * @param chapter Markdown, changed
 * @param lesson lesson number
 * @return none
 */
void calls_prose(calls_t *c, char *chapter, int lesson);

/**
 * @brief Read every lesson of a book
 *
 * @param c calls with the api read
 * @param folder folder with the lessons
 * @return number of lessons
 */
int calls_book(calls_t *c, const char *folder);

/**
 * @brief Write one table per group, only with functions that are used
 *
 * @param c calls
 * @param p page
 * @return number of functions written
 */
int calls_write(const calls_t *c, page_t *p);

#endif // CALLS_H
```

```c
// src/calls.c
#include "calls.h"
#include "code.h"
#include "raylib.h"
#include "repo.h"
#include <stddef.h>

// Every lesson folder.
static repo_t repo;

/**
 * @brief Count one call
 *
 * @param u use
 * @param lesson lesson number
 * @return none
 */
static void count_call(use_t *u, int lesson) {
  if (u->lessons == 0)
    u->first = lesson;
  u->lessons += u->lessons == 0 || u->last != lesson;
  u->last = lesson;
}

void calls_code(calls_t *c, char *code, int lesson) {
  char word[WORD_LEN];
  bool call;
  code_blank(code);
  for (const char *at = code; next_word(&at, word, &call);)
    if (call && api_find(&c->api, word) >= 0)
      count_call(&c->uses[api_find(&c->api, word)], lesson);
}

/**
 * @brief Remember the first chapter that calls and names a function
 *
 * @param u use
 * @param lesson lesson number
 * @return none
 */
static void teach(use_t *u, int lesson) {
  if (u->told || u->lessons == 0 || u->last != lesson)
    return;
  u->told = true, u->teacher = lesson;
}

void calls_prose(calls_t *c, char *chapter, int lesson) {
  char word[WORD_LEN];
  bool call;
  prose_blank(chapter);
  for (const char *at = chapter; next_word(&at, word, &call);)
    if (api_find(&c->api, word) >= 0)
      teach(&c->uses[api_find(&c->api, word)], lesson);
}

/**
 * @brief A lesson being read
 */
typedef struct {
  calls_t *calls; // Where to count.
  int lesson;     // Lesson number.
} visit_t;

/**
 * @brief Count the calls of one visited file
 *
 * @param user visit_t
 * @param path file path, not needed
 * @param text content
 * @return none
 */
static void visit_code(void *user, const char *path, const char *text) {
  visit_t *v = user;
  (void)path;
  char *copy = MemAlloc(TextLength(text) + 1);
  TextCopy(copy, text);
  calls_code(v->calls, copy, v->lesson);
  MemFree(copy);
}

/**
 * @brief Read the sources and the chapter of one lesson
 *
 * @param c calls
 * @param l lesson
 * @return none
 */
static void read_lesson(calls_t *c, const lesson_t *l) {
  visit_t v = {c, l->number};
  lesson_visit(l, ".c;.h", visit_code, &v);
  char *chapter = lesson_chapter(l);
  if (chapter != NULL)
    calls_prose(c, chapter, l->number);
  UnloadFileText(chapter);
}

int calls_book(calls_t *c, const char *folder) {
  int n = repo_open(&repo, folder);
  for (int i = 0; i < n; ++i)
    read_lesson(c, &repo.at[i]);
  return n;
}

/**
 * @brief Write one table row
 *
 * @param p page
 * @param f function
 * @param u its use
 * @return none
 */
static void write_row(page_t *p, const api_row_t *f, const use_t *u) {
  page_add(p, "| `%s` | %s | `0x%02X` | %d |\n", f->signature, f->about,
           (unsigned)(u->told ? u->teacher : u->first), u->lessons);
}

/**
 * @brief Write the title of a group and the head of its table
 *
 * @param p page
 * @param title title, or NULL when it stands there already
 * @return none
 */
static void write_head(page_t *p, const char *title) {
  if (title == NULL)
    return;
  page_add(p, "%s### %s\n\n", p->length ? "\n" : "", title);
  page_add(p, "| Function | What its author says | Lesson | Used in |\n");
  page_add(p, "| --- | --- | --- | --- |\n");
}

/**
 * @brief Write one group, when any of its functions is used
 *
 * @param c calls
 * @param p page
 * @param group index of the group
 * @return number of functions written
 */
static int write_group(const calls_t *c, page_t *p, int group) {
  int n = 0;
  for (int i = 0; i < c->api.count; ++i)
    if (c->api.rows[i].group == group && c->uses[i].lessons > 0)
      write_head(p, n++ == 0 ? c->api.groups[group] : NULL),
          write_row(p, &c->api.rows[i], &c->uses[i]);
  return n;
}

int calls_write(const calls_t *c, page_t *p) {
  int n = 0;
  for (int group = 0; group < c->api.group_count; ++group)
    n += write_group(c, p, group);
  return n;
}
```

```c
// src/list.h
#ifndef LIST_H
#define LIST_H

/**
 * @brief Read the headers and the lessons and show the tables
 *
 * @param headers folder with raylib.h
 * @param lessons folder with the lessons
 * @param document document to refresh, or NULL to print
 * @return 0 on success, 1 otherwise
 */
int list_run(const char *headers, const char *lessons, const char *document);

#endif // LIST_H
```

```c
// src/list.c
#include "list.h"
#include "calls.h"
#include "raylib.h"
#include <stdio.h>

// Everything found, and the text made from it.
static calls_t calls;
static page_t page;

/**
 * @brief Say on the error stream how much was found
 *
 * The error stream does not mix with the tables, so they can go to a file.
 *
 * @param used functions written
 * @param read lessons read
 * @return none
 */
static void sum_up(int used, int read) {
  fprintf(stderr, "%d of %d functions, %d lessons\n", used, calls.api.count,
          read);
}

int list_run(const char *headers, const char *lessons, const char *document) {
  SetTraceLogLevel(LOG_ERROR);
  if (!api_read(&calls.api, headers))
    return printf("no raylib headers in %s\n", headers), 1;
  int read = calls_book(&calls, lessons);
  sum_up(calls_write(&calls, &page), read);
  return page_show(&page, document, "functions") ? 0 : 1;
}
```

```c
// src/main.c
#include "list.h"
#include <stdio.h>

int main(int argc, char **argv) {
  if (argc >= 3)
    return list_run(argv[1], argv[2], argv[3]);
  return printf("usage: %s HEADERS LESSONS [DOCUMENT]\n", argv[0]), 1;
}
```

These files are unchanged:

| File | What it does | Explained in |
| --- | --- | --- |
| `src/repo.h`, `src/repo.c` | walks through the lessons and their files | `0xF8` |
| `src/page.h`, `src/page.c` | collects text and writes it into a document | `0xF8` |

## Build and run

```sh
cd lessons/0xF9-appendix-raylib
make run
```

It prints the tables you saw above and one last line on the error stream:

```text
235 of 928 functions, 256 lessons
```

`make refresh` writes the tables into this chapter. If your raylib is another version, run it and compare: a signature that changed will show up in the tables.

## Line by line

### api.c

- `api_find` looks for a name in the list and returns its place, or -1.
- `note_title` remembers a comment that may be a title. In `raylib.h` that is the first line of every block of comments. In the other two headers a title contains the words "Functions Definition" or "Functions Declaration", and we keep what stands behind the dash: "Vector2 math".
- `start_group` turns the title into a group, but only when a function follows. `raylib.h` has many comments that are not titles. Our first version made a group of each, filled all 128 places before the end of the file, and put every vector function under "Mesh generation functions".
- `read_comment` skips lines of dashes and hands the first line of a block to `note_title`. `inside` says whether the line before was a comment, too.
- `copy_part` copies the letters between two places. `word_start` walks back from the `(` to the start of the name. In `const char *GetFileName(` it stops behind the star.
- `fill` stores name, signature and comment. When the line has no comment of its own, as in `raymath.h`, it takes the comment line above.
- `read_function` checks that there is room and a pair of parentheses, then calls `fill`.
- `read_line` decides what a line is. `api_parse` reads a whole text, `read_header` a file, and `api_read` all three files. `&&` stops at the first missing one.

### code.c

- `line_end` finds the end of a line. A backslash at the end of a `#define` means that it goes on in the next line.
- `quote_end` finds the closing quote. It jumps over two signs after a backslash, so `"\""` is one string with one sign in it.
- `star_end` finds the end of a comment with stars. `skip_end` asks which of the three it is, and returns the same place when it is code.
- `wipe` writes the spaces. `code_blank` and `prose_blank` use it, the second one for the listings of a chapter.
- `in_name` says whether a sign may be part of a name, and `name_length` counts such signs.
- `next_word` moves to the next name and steps over numbers. Without that, `0x1F` would give the word `x1F`. It also looks ahead for the `(`.

### calls.c

- `count_call` counts a lesson once. Example: `Clamp` is called three times in lesson 1 and once in lesson 2. The first call sets `lessons` to 1, the next two change nothing, and lesson 2 makes it 2.
- `calls_code` blanks a source and counts its calls. `calls_prose` does the same with a chapter and calls `teach`, which writes down the first lesson that fits the rule.
- `visit_code` copies the text before it is blanked. `read_lesson` counts all sources of a lesson first and reads its chapter after that. `calls_book` goes through all lessons.
- `write_row`, `write_head` and `write_group` write the tables. A group without a used function writes nothing. `calls_write` adds up how many functions were written.

### list.c

- `sum_up` prints the last line to the error stream, so that `./list ... > file.md` holds only the tables.
- `list_run` joins all steps and returns the exit code.

## Under the hood

### Why not a real C parser?

A parser understands the whole language. It would also see calls that are hidden in macros. Ours is one short file and knows only comments, strings and names. For the question "which names are called?" that is enough, because raylib names look like nothing else in our code. We checked the answer with a second program in another language, written with other rules. Both found the same functions.

### 928 names, thousands of files

For every word that is followed by `(`, `api_find` compares up to 928 names. That sounds slow, but most comparisons end at the first letter. The whole book takes about one second. A hash table, as in lesson `0x11`, would be faster, and it is not needed.

## Testing

`make test` prints:

```text
calls: headers, uses, teacher, listing, tables: ok
code: blank, open end, prose, words: ok
```

- **headers:** two tiny headers in the test have a note, two groups and a comment with a dash. Names, signatures, comments and groups must be exact.
- **uses:** a call in a comment and a function without `(` do not count.
- **teacher and listing:** a chapter that names a function without using it is not its teacher, and neither is one that shows it only in a listing.
- **code:** the blanked text must be equal, sign by sign. Strings and comments that never end must not lead the program out of the text.

Broken on purpose, each version was caught: not blanking comments, not blanking listings, counting names without `(`, forgetting the backslash in strings, and taking every comment with a dash for a title. The first two got through at first, because the test used a function that was called in the same lesson anyway. We changed the test.

## Common mistakes

- **Trusting an old list.** Pages on the internet often describe another version of raylib, and signatures can change from one version to the next. The header on your disk is always right for you.
- **Forgetting the partner.** Most functions named `Load...` have an `Unload...`, and every `Begin...` has an `End...`.
- **Keeping the result of `TextFormat`.** It uses a few buffers again and again. Copy the text when you need it later.

## Checkpoint

You are done when

- you find `DrawTexturePro` in the tables and know which lesson to open,
- you can say why `// CloseWindow()` does not count,
- `make test` prints the two lines.

## Exercises

1. What does `code_blank` make of `a = 'x'; // b`?
2. `InitWindow` is called in nearly every lesson. What does `count_call` do at the second call in the same lesson?
3. Find a function in `raylib.h` that the book never uses. Which command shows all of them?
4. Add the constants to the list, such as `KEY_ESCAPE`. Where are they, and what must change?

## Answers

1. `a =    ;     `: the string and the comment are spaces, everything else keeps its place.
2. `lessons` is not 0 and `last` is equal to the lesson, so it adds 0.
3. There are more than 700. `list` can show them when you turn the test `lessons > 0` in `write_group` into `lessons == 0`.
4. They stand in `enum` blocks of `raylib.h`, one per line. You need a second reader for those lines, and `calls_code` must also accept words without `(`.

## What you learned

- The header of a library is its most exact manual.
- Blanking comments and strings makes a search in code honest.
- A rule that a program can check is worth more than a list typed by hand, as long as you say what the rule cannot see.

## Next

The pictures come from another tool: [0xFA - Appendix: Aseprite](chapter-0xFA-appendix-aseprite.md).

# Virtual Reality

Talk to Unreal is a mixed-reality assembly guide. The Windows preview has a paginated PDF manual beside a scrollable assistant conversation.

## Try the Windows interface

1. Open `VRProject/VRProject.uproject` in Unreal Engine 5.8.4 and press **Play**.
2. Select **Open PDF** and choose a local manual. Flip through its pages with **Previous** and **Next**. The viewer runs on Windows independently of the Python server.
3. Start the server below and type an English question in **Assistant**. Press **Enter** or **Send** to see it and the server reply in the conversation.

The current FastAPI server echoes each question. Manual-grounded answers and voice input are planned in the pitch.

## Try the HUD through Quest Link

1. Connect the headset through Meta Quest Link and select Meta as the active OpenXR runtime. Enable **Developer Runtime Features** and **Passthrough over Meta Quest Link** in the Link app, then restart Unreal.
2. Select **VR Preview** from Unreal's Play menu. The headset view has two head-relative panels with a gap in the middle for the physical workspace. The OpenXR passthrough underlay is enabled when the runtime exposes `XR_FB_passthrough`.
3. Use the right controller trigger to click panel buttons. Use **X** to go back and **A** to go forward. The Windows file dialog opens on the monitor. To load the PDF when launching a PC preview, pass `-ManualPDF="C:\path\to\manual.pdf"`.

For a monitor-only test of the spatial layout, launch the project in game mode with `-ManualHudPreview`. Use the mouse or the left and right arrow keys to navigate. Standard **Play** still opens the flat desktop interface.

## Start the server

In PowerShell, open the repository root. Run the first two commands to set up the Python environment on a new PC. Run the last command to start the server.

```powershell
py -3.10 -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r server\requirements.txt
.\.venv\Scripts\python.exe -m uvicorn server.main:app --host 127.0.0.1 --port 8000
```

Keep the server running and test it from a second terminal.

```powershell
Invoke-RestMethod 'http://127.0.0.1:8000/health'
Invoke-RestMethod -Method Post -Uri 'http://127.0.0.1:8000/query' -ContentType 'application/json' -Body '{"text":"Hello Unreal"}'
```

The second request returns `{"status":"echo","reply":"Received: Hello Unreal"}`. The server returns HTTP 422 if the text is blank, missing, or a value other than a string. See the [interactive API docs](http://127.0.0.1:8000/docs) while the server is running.

## Test the connection in Unreal

1. Install Unreal Engine 5.8.4 from the Epic Games Launcher. On Windows, build with Visual Studio 2022 17.14, the **Game development with C++** workload, MSVC v143 14.44, and Windows SDK 10.0.22621.0 or later. [C++ setup for UE 5.8](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.8)
2. Open `VRProject/VRProject.uproject` and build the module if the editor prompts you.
3. Create a test level and set its **GameMode Override** to `GameModeBase` in **World Settings**. In the Level Blueprint, connect `Event BeginPlay` to `Send Local Text Query` and set `Text` to `Hello Unreal`. Connect `Completed` to a `Print String` node using `Reply`. Connect `Failed` to another `Print String` node using `Error`.
4. With the Python server running, press **Play**. The test passes when Unreal displays `Received: Hello Unreal`.

## Course requirements

The course prototype must accept written requests in either Italian or English, as chosen by the team. In response, it can perform an action in Unreal, ask for clarification, decline an out-of-scope request, or ask for confirmation. The final project requires 5 to 8 actions and an evaluation with at least 20 requests, including at least 5 out-of-scope requests.

The tutor suggests a shopping list or assembly instructions as possible scenarios. She recommends an embedding model and a reranker to select the action, and a small local model running through Ollama to extract the parameters. The tutorial uses Unreal 5.6 and demonstrates a similar HTTP exchange. [Gaia Lorenzoni's tutorial](https://github.com/Gaia96/talk_to_Unreal)

The project pitch uses Quest passthrough and voice as the primary controls, with typed questions and manual page controls as fallbacks. Custom 3D assets, animations and photo input are optional extensions. The course requires students to disclose which AI assistants they used during development. We used Codex for the initial setup and Unreal interface.

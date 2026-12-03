# Virtual Reality

Unreal Engine provides the interface and talks to a Python server on the same PC. The current prototype tests this connection over HTTP. `POST /query` echoes the submitted text and returns the status `echo`.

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
3. Open or create a level. In its Level Blueprint, connect `Event BeginPlay` to `Send Local Text Query` and set `Text` to `Hello Unreal`. Connect `Completed` to a `Print String` node using `Reply`. Connect `Failed` to another `Print String` node using `Error`.
4. With the Python server running, press **Play**. The test passes when Unreal displays `Received: Hello Unreal`.

## Course requirements

The course prototype must accept written requests in either Italian or English, as chosen by the team. In response, it can perform an action in Unreal, ask for clarification, decline an out-of-scope request, or ask for confirmation. The final project requires 5 to 8 actions and an evaluation with at least 20 requests, including at least 5 out-of-scope requests.

The tutor suggests a shopping list or assembly instructions as possible scenarios. She recommends an embedding model and a reranker to select the action, and a small local model running through Ollama to extract the parameters. The tutorial uses Unreal 5.6 and demonstrates a similar HTTP exchange. [Gaia Lorenzoni's tutorial](https://github.com/Gaia96/talk_to_Unreal)

VR and voice input are optional extensions. The tutor also suggests Quest passthrough. The course requires students to disclose which AI assistants they used during development. We used Codex for the initial setup.

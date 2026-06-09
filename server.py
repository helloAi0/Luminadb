# server.py
import subprocess
import os
from fastapi import FastAPI, HTTPException
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import FileResponse # <-- Added to safely stream static files
from pydantic import BaseModel

app = FastAPI(title="LuminaDB Engine Gateway")

# Allow your frontend port to talk to the backend securely
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

class QueryRequest(BaseModel):
    sql: str

EXE_PATH = r".\build\Release\luminadb.exe"

# --- NEW ROOT ROUTE TO SERVE FRONTEND ---
@app.get("/")
async def serve_frontend():
    frontend_path = os.path.join("frontend", "index.html")
    if not os.path.exists(frontend_path):
        raise HTTPException(status_code=404, detail="frontend/index.html file not found in workspace.")
    return FileResponse(frontend_path)
# ----------------------------------------

@app.post("/api/execute")
async def execute_query(request: QueryRequest):
    if not os.path.exists(EXE_PATH):
        raise HTTPException(status_code=500, detail="LuminaDB engine binary not found. Please compile first.")
    
    try:
        # Start the database executable, pass the query, close the stdin stream, and catch output
        process = subprocess.Popen(
            [EXE_PATH],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True
        )
        
        # We append exit to cleanly close the REPL session after getting our output
        full_input = f"{request.sql}\nexit\n"
        stdout, stderr = process.communicate(input=full_input)
        
        if process.returncode != 0 and not stdout:
            return {"success": False, "error": stderr or "Engine crashed during execution."}

        # Parse the raw console streams out into something readable for the UI
        lines = stdout.splitlines()
        parsed_output = []
        capture_zone = False
        headers = []
        rows = []

        for line in lines:
            if "--- QUERY RESULT SET ---" in line:
                capture_zone = True
                continue
            if capture_zone and "Execution completed" in line:
                capture_zone = False
                continue
            if capture_zone:
                if line.startswith("|") and not line.startswith("------------------------"):
                    # Extract clean tokens inside the text pipes
                    parts = [p.strip() for p in line.split("|")[1:-1] if p.strip()]
                    if not headers:
                        headers = parts
                    else:
                        rows.append(parts)
                parsed_output.append(line)

        return {
            "success": True,
            "raw_logs": lines,
            "headers": headers,
            "rows": rows
        }

    except Exception as e:
        raise HTTPException(status_code=500, detail=str(e))

if __name__ == "__main__":
    import uvicorn
    uvicorn.run(app, host="127.0.0.1", port=8000)
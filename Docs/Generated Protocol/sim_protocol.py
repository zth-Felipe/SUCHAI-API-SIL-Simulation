import json
import os

API_SIL_PATH_FS = 'fs_protocol_generated.h'
API_SIL_PATH_SIMULATOR = 'sim_protocol_generated.py'

def generate_code():
    # --- Generate header C ---
    with open('protocol.json', 'r') as f:
        data = json.load(f)

    c_content = "// AUTO-GENERATED FILE.\n"
    c_content += "#ifndef SIM_PROTOCOL_GENERATED_H\n"
    c_content += "#define SIM_PROTOCOL_GENERATED_H\n\n"

    for sys_name, sys_data in data.items():
        c_content += f"#define SIM_{sys_name}_ID {sys_data['id']}\n"
        for cmd_name, cmd_id in sys_data['cmds'].items():
            c_content += f"#define SIM_{sys_name}_ADDR_{cmd_name} {cmd_id}\n"
        c_content += "\n"
    c_content += "#endif\n"
    c_content += "You can add more lines after this point\n"

    with open(API_SIL_PATH_FS, 'w') as f:
        f.write(c_content)
    print("Header C Generated.\n")


    # --- 2. Generate clase PYTHON ---
    py_content = "# AUTO-GENERATED FILE. DO NOT EDIT.\n\n"
    py_content += "class SimProtocol:\n"

    for sys_name, sys_data in data.items():
        py_content += f"    SIM_{sys_name}_ID = {sys_data['id']}\n"
        for cmd_name, cmd_id in sys_data['cmds'].items():
            py_content += f"    SIM_{sys_name}_ADDR_{cmd_name} = {cmd_id}\n"
        py_content += "\n"

    with open(API_SIL_PATH_SIMULATOR, 'w') as f:
        f.write(py_content)
    print("Module Python Generated.")

if __name__ == "__main__":
    generate_code()
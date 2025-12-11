import json
from typing import Any, Dict, Optional, Callable, Tuple

class SimResponse:
    """
    Fabric of standard response.
    Ensures that the JSON that comes out of Python is identical to the one expected by C.
    """
    @staticmethod
    def success(data: Optional[Dict[str, Any]] = None) -> Dict[str, Any]:
        """Return a successful response (Status 1)."""
        response = {"status": 1}
        if data:
            response["data"] = data
        return response

    @staticmethod
    def error(code: int = 0, message: str = "Unknown Error") -> Dict[str, Any]:
        """Return an error response (Status 0)."""
        return {
            "status": 0,
            "error_code": code,
            "error_msg": message
        }

class SimRouter:
    """
    Class which helps the simulator with automatic routing capability.
    """
    def __init__(self):
        # Tabla de enrutamiento: (sys_id, cmd_id) -> funcion_manejadora
        self._routes: Dict[Tuple[int, int], Callable] = {}

    def load_protocol(self, json_path: str):
        """
        Read the protocol.json file and look for methods in the matching child class
        with the pattern 'handle_SISTEMA_COMANDO'.
        Example: If the JSON has "EPS" -> "HKP", will search 'self.handle_EPS_HKP'.
        """
        try:
            with open(json_path, 'r') as f:
                protocol = json.load(f)

            print(f"[SimCore] Loading protocol from {json_path}...")
            count = 0

            for sys_name, sys_data in protocol.items():
                # sys_data['id']
                sys_id = sys_data.get('id')
                cmds = sys_data.get('cmds', {})

                for cmd_name, cmd_id in cmds.items():
                    # Build the expected function name
                    handler_name = f"handle_{sys_name}_{cmd_name}"

                    # Introspection to see if the function exists in 'self'
                    if hasattr(self, handler_name):
                        handler = getattr(self, handler_name)
                        self._routes[(sys_id, cmd_id)] = handler
                        print(f"   [OK] Registered route: {sys_name}:{cmd_name} ({sys_id}:{cmd_id}) -> {handler_name}")
                        count += 1
                    else:
                        print(f"   [--] Pending: No implementation found for {handler_name}")

            print(f"[SimCore] Total loaded routes: {count}")

        except Exception as e:
            print(f"[SimCore] Critical error loading protocol: {e}")

    def route_request(self, request: Dict[str, Any]) -> Dict[str, Any]:
        """
        Receives the raw request, extracts ID/CMD and executes the corresponding handler.
        """
        sys_id = request.get("id")
        cmd_id = request.get("cmd")
        payload = request.get("payload", {})

        # 1. Search handler
        handler = self._routes.get((sys_id, cmd_id))

        if not handler:
            print(f"[SimCore] 404 - Handler not found for ID={sys_id} CMD={cmd_id}")
            return SimResponse.error(404, f"Command {sys_id}:{cmd_id} not implemented")

        # 2. Run protected handler
        try:
            # Only the payload is passed; the function doesn't need to know about IDs.
            return handler(payload)
        except Exception as e:
            print(f"[SimCore] 500 - Error running handler: {e}")
            return SimResponse.error(500, str(e))
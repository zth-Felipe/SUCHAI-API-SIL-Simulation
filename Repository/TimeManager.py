import zmq
import struct
import threading
import time
from datetime import datetime


class TimeManager:
    def __init__(self, pub_address="tcp://127.0.0.1:5558", fallback_timeout=5):
        """
        Initialize the TimeManager as a ZMQ SUB client.
        Connect to the 'publisher_thread' of the Interface-SIL - time_server.py file
        to receive the centralized simulation time.
        """
        self._running = True
        self.fallback_timeout = fallback_timeout        # Segundos para activar el fallback

        # --- Variables de estado ---
        self._lock = threading.Lock()
        self._current_sim_time = time.time()            # Current simulation time (from ZMQ)
        self._is_in_fallback = False                    # Flag for fallback mode
        self._last_known_sim_time = 0.0                 # Sim time saved on fallback
        self._fallback_start_real_time = 0.0            # Real time saved on fallback
        self._last_pulse_real_time = time.time()        # Save the real time of the last received pulse

        # --- Configure the ZMQ socket ---
        self.ctx = zmq.Context()
        self.sub_sock = self.ctx.socket(zmq.SUB)

        # --- Timeout 1 second ---
        self.sub_sock.setsockopt(zmq.RCVTIMEO, 1000)    # 1 second

        print(f"[TimeManager] Connecting to the publisher in {pub_address}...")
        self.sub_sock.connect(pub_address)

        # Subscribe
        self.sub_sock.setsockopt_string(zmq.SUBSCRIBE, "sim/time")
        print(f"[TimeManager] Connected and subscribed.")

        # Start the thread that listens for weather updates
        self.update_thread = threading.Thread(target=self._run_update, daemon=True)
        self.update_thread.start()

    def _run_update(self):
        """
        Internal thread that continuously receives updates from the time_server.
        """
        while self._running:
            try:
                msg_bytes = self.sub_sock.recv()              # MAX 1 second
                # In C send: "sim/time <time> <speed>"
                msg_str = msg_bytes.decode('utf-8')
                parts = msg_str.split()
                if len(parts) > 2:
                    # parts[0] is "sim/time"
                    # parts[1] is the timestamp
                    new_time = float(parts[1])

                    with self._lock:
                        self._current_sim_time = new_time
                        # Update the last pulse in real time
                        self._last_pulse_real_time = time.time()
                        # If is in fallback, it announces that it has re-synchronized
                        if self._is_in_fallback:
                            print(f"[TimeManager] RE-SYNC: Connection to time_server RESTORED.")
                            print(f"[TimeManager] New Sim Time: {datetime.fromtimestamp(new_time)}")
                            self._is_in_fallback = False
                        # Print time
                        # print(f"[TimeManager] Tick: {datetime.fromtimestamp(new_time)}")
            except zmq.Again:
                # Timeout: No data arrived from server C
                self._handle_timeout()
            except ValueError:
                print(f"[TimeManager] Formatting error: Could not convert '{msg_str}' to float")
            except Exception as e:
                if self._running:
                    print(f"[TimeManager] Critical error in thread: {e}")
                break
        print("[TimeManager] Update thread stopped.")

    def _handle_timeout(self):
        """Separate logic to handle lack of signal"""
        if self._is_in_fallback:
            return

        real_time_since_last = time.time() - self._last_pulse_real_time
        if real_time_since_last > self.fallback_timeout:
            with self._lock:
                print(f"[TimeManager] ALERT: No signal for {int(real_time_since_last)}s -> LOCAL FALLBACK.")
                self._is_in_fallback = True
                self._last_known_sim_time = self._current_sim_time
                self._fallback_start_real_time = time.time()

    def get_time(self) -> float:
        """
        Retrieves the most recent simulation timestamp (in seconds).
        This function is fast and non-blocking.
        Handles fallback mode if enabled.
        """
        # --- Get logic with fallback ---
        with self._lock:
            if self._is_in_fallback:
                # Fallback Mode: Calculates time locally
                elapsed_fallback_time = time.time() - self._fallback_start_real_time
                return self._last_known_sim_time + elapsed_fallback_time
            else:
                # Normal Mode: Returns the last ZMQ time
                return self._current_sim_time

    def get_datetime(self) -> datetime:
        """
        Gets a more recent simulation datetime object.
        """
        ts = self.get_time()
        return datetime.fromtimestamp(ts)

    def stop(self):
        """
        Stop the update thread and close the ZMQ sockets.
        """
        print("[TimeManager] Stopping TimeManager...")
        self._running = False
        if self.update_thread.is_alive():
            # Espera a que el hilo termine
            self.update_thread.join(timeout=1.0)

        self.sub_sock.close()
        self.ctx.term()
        print("[TimeManager] Stopped.")
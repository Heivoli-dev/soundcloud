"""Native desktop interface for SoundCloud powered by Heivoli Network."""
import argparse
import queue
import threading
import tkinter as tk
from tkinter import ttk
from core import CompanionError, SoundCloudSearch, WiiClient, VERSION

class CompanionApp:
    def __init__(self, root, args):
        self.root, self.client, self.searcher = root, WiiClient(), SoundCloudSearch()
        self.events = queue.Queue()
        self.results = []
        self.sent = []
        self.closed = threading.Event()
        self.connected = False
        self.searching = False
        self.connection_busy = False
        root.title("SoundCloud — powered by Heivoli Network")
        root.geometry("920x690")
        root.minsize(800, 620)
        root.configure(background="#edf4f8")
        root.protocol("WM_DELETE_WINDOW", self.close)
        style = ttk.Style(root)
        style.theme_use("clam")
        style.configure("TFrame", background="#edf4f8")
        style.configure("Card.TFrame", background="white")
        style.configure("TLabel", background="#edf4f8", foreground="#263b4b", font=("Helvetica", 12))
        style.configure("Card.TLabel", background="white")
        style.configure("Muted.TLabel", foreground="#627989", font=("Helvetica", 11))
        style.configure("TEntry", padding=7, font=("Helvetica", 13))
        style.configure("TButton", padding=(15, 9), font=("Helvetica", 12))
        style.configure("Orange.TButton", background="#ff7220", foreground="white", borderwidth=0)
        style.map("Orange.TButton", background=[("active", "#e96010"), ("disabled", "#efc8b3")])
        style.configure("Treeview", rowheight=37, font=("Helvetica", 12), background="white", fieldbackground="white", borderwidth=0)
        style.configure("Treeview.Heading", font=("Helvetica", 11, "bold"), padding=8)
        frame = ttk.Frame(root, padding=26)
        frame.pack(fill="both", expand=True)
        header = ttk.Frame(frame)
        header.pack(fill="x", pady=(0, 20))
        ttk.Label(header, text="SoundCloud", font=("Helvetica", 29, "bold"), foreground="#ff7220").pack(anchor="w")
        ttk.Label(header, text="powered by Heivoli Network  ·  Compagnon Wii", style="Muted.TLabel").pack(anchor="w", pady=(3, 0))
        card = ttk.Frame(frame, style="Card.TFrame", padding=18)
        card.pack(fill="x")
        ttk.Label(card, text="Connecter votre Wii", style="Card.TLabel", font=("Helvetica", 16, "bold")).grid(row=0, column=0, columnspan=4, sticky="w", pady=(0, 12))
        self.ip = tk.StringVar(value=args.ip or "")
        self.port = tk.StringVar(value=str(args.port))
        self.code = tk.StringVar(value=args.code or "")
        for index, (caption, variable, width) in enumerate((("IP de la Wii", self.ip, 21), ("Port", self.port, 7), ("Code affiché sur la Wii", self.code, 14))):
            ttk.Label(card, text=caption, style="Card.TLabel").grid(row=1, column=index, sticky="w", padx=(0, 12))
            entry = ttk.Entry(card, textvariable=variable, width=width)
            entry.grid(row=2, column=index, sticky="ew", padx=(0, 12), pady=(5, 0))
            entry.bind("<Return>", lambda event: self.connect())
            if index == 0:
                root.after(300, entry.focus_set)
        self.connect_button = ttk.Button(card, text="Connecter", style="Orange.TButton", command=self.connect)
        self.connect_button.grid(row=2, column=3, sticky="ew", pady=(5, 0))
        card.columnconfigure(0, weight=1)
        self.connection_status = tk.StringVar(value="Ouvrez SoundCloud sur la Wii : son IP, son port et son code s’affichent à l’écran.")
        ttk.Label(frame, textvariable=self.connection_status, style="Muted.TLabel", wraplength=850).pack(anchor="w", pady=(12, 16))
        search_row = ttk.Frame(frame)
        search_row.pack(fill="x")
        self.query = tk.StringVar()
        search_entry = ttk.Entry(search_row, textvariable=self.query)
        search_entry.pack(side="left", fill="x", expand=True, padx=(0, 10))
        search_entry.bind("<Return>", lambda event: self.search())
        self.search_button = ttk.Button(search_row, text="Rechercher sur SoundCloud", command=self.search)
        self.search_button.pack(side="right")
        self.notice = tk.StringVar(value="Recherche expérimentale gratuite. Les titres envoyés s’affichent sur la Wii ; l’audio reste à développer.")
        ttk.Label(frame, textvariable=self.notice, style="Muted.TLabel", wraplength=850).pack(anchor="w", pady=(10, 12))
        listing = ttk.Frame(frame)
        listing.pack(fill="both", expand=True)
        self.table = ttk.Treeview(listing, columns=("title", "artist", "access"), show="headings", selectmode="extended")
        for name, title, width in (("title", "Titre", 420), ("artist", "Artiste", 230), ("access", "Accès", 90)):
            self.table.heading(name, text=title)
            self.table.column(name, width=width, minwidth=60)
        self.table.pack(side="left", fill="both", expand=True)
        scroll = ttk.Scrollbar(listing, orient="vertical", command=self.table.yview)
        scroll.pack(side="right", fill="y")
        self.table.configure(yscrollcommand=scroll.set)
        bottom = ttk.Frame(frame)
        bottom.pack(side="bottom", fill="x", pady=(16, 0), before=listing)
        self.send_button = ttk.Button(bottom, text="Envoyer à la Wii (3 titres max.)", style="Orange.TButton", command=self.send, state="disabled")
        self.send_button.pack(side="left")
        ttk.Label(bottom, text="Même réseau local · Aucun QR code", style="Muted.TLabel").pack(side="right")
        root.after(100, self.drain)
        threading.Thread(target=self.keep_alive, daemon=True).start()

    def background(self, task, success, failure=None):
        def run():
            try:
                result = task()
                self.events.put((success, result))
            except Exception as error:
                message = str(error) if isinstance(error, CompanionError) else "Une erreur est survenue. Réessayez."
                self.events.put((failure or self.show_error, message))
        threading.Thread(target=run, daemon=True).start()

    def drain(self):
        if self.closed.is_set():
            return
        while True:
            try:
                callback, value = self.events.get_nowait()
            except queue.Empty:
                break
            callback(value)
        self.root.after(100, self.drain)

    def show_error(self, message):
        self.notice.set(message)

    def connect(self):
        if self.connection_busy:
            return
        if self.connected:
            self.connection_busy = True
            self.background(self.client.disconnect, lambda _: self.disconnected("Déconnecté."), lambda error: self.disconnected(error))
            return
        self.connection_busy = True
        self.connect_button.configure(state="disabled")
        self.connection_status.set("Connexion à la Wii…")
        ip, port, code = self.ip.get(), self.port.get(), self.code.get()
        self.background(lambda: self.client.connect(ip, port, code), self.connected_ok, self.connection_failed)

    def connected_ok(self, status):
        self.connected = True
        self.connection_busy = False
        device = "au simulateur local" if status.get("simulated") else "à la Wii"
        self.connection_status.set(f"Connecté {device} — {self.client.base.removeprefix('http://')}")
        self.connect_button.configure(text="Déconnecter", state="normal")
        self.send_button.configure(state="normal" if self.results else "disabled")

    def connection_failed(self, error):
        self.disconnected(error)

    def disconnected(self, message):
        self.connected = False
        self.connection_busy = False
        self.connect_button.configure(text="Connecter", state="normal")
        self.send_button.configure(state="disabled")
        self.connection_status.set(message)

    def keep_alive(self):
        failures = 0
        while not self.closed.wait(5):
            if not self.connected or self.connection_busy:
                continue
            try:
                self.client.heartbeat()
                failures = 0
            except CompanionError as error:
                failures += 1
                if failures >= 2:
                    self.events.put((self.disconnected, str(error)))
                    failures = 0

    def search(self):
        if self.searching:
            return
        self.searching = True
        query = self.query.get()
        self.search_button.configure(state="disabled")
        self.notice.set("Recherche SoundCloud en cours…")
        self.background(lambda: self.searcher.search(query), self.search_done, self.search_failed)

    def search_failed(self, error):
        self.searching = False
        self.search_button.configure(state="normal")
        self.show_error(error)

    def search_done(self, tracks):
        self.searching = False
        self.search_button.configure(state="normal")
        self.results = tracks
        self.table.delete(*self.table.get_children())
        for index, track in enumerate(tracks):
            self.table.insert("", "end", iid=str(index), values=(track["title"], track["artist"], {"SNIP": "Extrait", "BLOCK": "Limité", "ALLOW": "Public"}.get(track["access"], "À vérifier")))
        self.table.selection_set(tuple(str(i) for i in range(min(3, len(tracks)))))
        self.send_button.configure(state="normal" if self.connected and tracks else "disabled")
        self.notice.set(f"{len(tracks)} résultats. Choisis jusqu’à trois titres à afficher sur la Wii. Aucun audio pour le moment.")

    def send(self):
        if not self.connected:
            return
        selection = self.table.selection()
        if not selection or len(selection) > 3:
            self.show_error("Choisis de un à trois titres dans la liste.")
            return
        tracks = [self.results[int(index)] for index in selection]
        self.send_button.configure(state="disabled")
        def done(result):
            self.sent = tracks
            self.send_button.configure(state="normal" if self.connected else "disabled")
            self.notice.set(f"{result['received']} titres envoyés à la Wii. Leur affichage est prêt ; la lecture audio reste à développer.")
        def failed(message):
            self.send_button.configure(state="normal" if self.connected else "disabled")
            self.show_error(message)
        self.background(lambda: self.client.send_tracks(tracks), done, failed)

    def close(self):
        self.closed.set()
        threading.Thread(target=self.client.disconnect, daemon=True).start()
        self.root.destroy()

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--ip", default="")
    parser.add_argument("--port", default=3211, type=int)
    parser.add_argument("--code", default="")
    args = parser.parse_args()
    root = tk.Tk()
    CompanionApp(root, args)
    root.mainloop()

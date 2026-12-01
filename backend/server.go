package main

import (
	"encoding/json"
	"log"
	"net/http"
	"os"
	"path/filepath"

	"github.com/gorilla/websocket"
)

func launchServer() {
	path, _ := os.Executable()
	dir := filepath.Dir(path) + "/mobile"

	mux := http.NewServeMux()
	mux.HandleFunc("/register", registerHandler)
	mux.HandleFunc("/login", loginHandler)
	mux.HandleFunc("/logout", logoutHandler)
	mux.HandleFunc("/protected", protectedRouteHandler)
	mux.HandleFunc("/buttons", buttonsHandler)
	mux.HandleFunc("/ws", wsHandler)
	mux.Handle("/", http.FileServer(http.Dir(dir)))

	port := ":8080"
	log.Println("Serving app at " + getLanIp() + port)
	generateQr("http://" + getLanIp() + port)


	log.Println(http.ListenAndServe(port, mux))
}

var allowedOrigins = map[string]struct{}{
	"http://192.168.0.131:8080": {},
	"http://localhost:8080":     {},
}
var upgrader = websocket.Upgrader{
	CheckOrigin: func(r *http.Request) bool {
		origin := r.Header.Get("Origin")
		_, ok := allowedOrigins[origin]
		return origin != "" && ok
	},
}

func wsHandler(w http.ResponseWriter, r *http.Request) {
	var userID int
	var err error
	if userID, err = Authorize(r); err != nil {
		err := http.StatusUnauthorized
		http.Error(w, "Unauthorized", err)
		return
	}

	log.Printf("WebSocket request: origin=%q host=%q", r.Header.Get("Origin"), r.Host)

	conn, err := upgrader.Upgrade(w, r, nil)
	if err != nil {
		log.Printf("WebSocket upgrade failed: %v", err)
		return
	}
	defer conn.Close()

	for {
		_, message, err := conn.ReadMessage()

		if err != nil {
			log.Println(err)
			return
		}
		buttonDecoder(string(message), userID)
	}
}

func buttonsHandler(w http.ResponseWriter, r *http.Request) {

	if r.Method != http.MethodGet {
		err := http.StatusMethodNotAllowed
		http.Error(w, "invalid request method", err)
		return
	}
	var userID int
	var err error
	if userID, err = Authorize(r); err != nil {
		err := http.StatusUnauthorized
		http.Error(w, "Unauthorized", err)
		return
	}

	response, err := getUserButtons(ctx, userID)
	if err != nil {
		return
	}

	json.NewEncoder(w).Encode(response)
}

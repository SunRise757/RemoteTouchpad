package main

import (
	"context"
	"log"
	"os/exec"
)

func main() {
	checkDependencies()

	initDb()
	defer db.Close(context.Background())

	cmd := exec.Command("ydotoold")
	defer cmd.Cancel()
	go cmd.Run()

	launchServer()
	log.Println("Hello, World!")
}

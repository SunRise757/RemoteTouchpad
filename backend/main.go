package main

import (
	"os/exec"
)

func main() {
	checkDependencies()

	initDb()
	defer db.Close()

	cmd := exec.Command("ydotoold")
	defer cmd.Cancel()
	go cmd.Run()

	launchServer()
}

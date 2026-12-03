package main

import (
	"context"
	"log"

	"github.com/jackc/pgx/v5"
)

var db *pgx.Conn

func initDb() {
	//ALTER ROLE "admin" SUPERUSER CREATEDB CREATEROLE INHERIT LOGIN REPLICATION BYPASSRLS;

	//this should be in .env file
	//dbUrl := "postgres://admin:password@localhost:5432/remote_touchpad"
	dbUrl := "postgres://app:password@localhost:5431/remote_touchpad"

	var err error
	db, err = pgx.Connect(context.Background(), dbUrl)
	if err != nil {
		log.Printf("Unable to connect to database: %v\n", err)
	}

	_, err = db.Exec(context.Background(), `
		CREATE TABLE IF NOT EXISTS users (
			id SERIAL PRIMARY KEY,
			username VARCHAR(255) UNIQUE NOT NULL,
			password VARCHAR(255) NOT NULL,
			session_token VARCHAR(255),
			csrf_token VARCHAR(255)
		)
	`)
	if err != nil {
		log.Printf("Unable to create table users: %v\n", err)
		return
	}

	//add test user
	hashedPassword, _ := hashPassword("password")
	_, err = db.Exec(context.Background(), `
		INSERT INTO users (id, username, password)
		VALUES (1, 'admin', $1)
		ON CONFLICT (username) DO NOTHING
	`, hashedPassword)

	if err != nil {
		log.Printf("Unable to add test user: %v\n", err)
		return
	}

	_, err = db.Exec(context.Background(), `
		CREATE TABLE IF NOT EXISTS user_buttons (
			id SERIAL PRIMARY KEY,
			user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
			name VARCHAR(255) NOT NULL,
			action VARCHAR(255) NOT NULL,
			type VARCHAR(20) NOT NULL DEFAULT 'button',
				CHECK (type IN ('button', 'toggle', 'macro')),
			position INTEGER NOT NULL DEFAULT 0,
			location VARCHAR(20) NOT NULL,
        		CHECK (location IN ('bottom', 'right', 'left', 'top')),
			UNIQUE (user_id, name)
		)
	`)
	if err != nil {
		log.Printf("Unable to create table user_buttons: %v\n", err)
		return
	}
}

type UserButton struct {
	Name     string
	Action   string
	Type     string
	Location string
}

var userMacroCache = map[int]map[string]UserButton{}

func createUserDefaultButtons(ctx context.Context, userID int) (m map[string]any, err error) {
	m = map[string]any{}
	log.Println("creating user default buttons")

	defaultButtons := []UserButton{
		{"esc", "ESC", "button", "left"},
		{"delete", "DELETE", "button", "left"},
		{"backspace", "BACKSPACE", "button", "left"},
		{"ctrl", "LEFTCTRL", "toggle", "bottom"},
		{"win", "LEFTMETA", "toggle", "bottom"},
		{"alt", "LEFTALT", "toggle", "bottom"},
		{"shift", "LEFTSHIFT", "toggle", "bottom"},
		{"tab", "TAB", "button", "bottom"},
		{"capslock", "CAPSLOCK", "button", "bottom"},
		{"enter", "ENTER", "button", "bottom"},
		{"up", "UP", "button", "right"},
		{"down", "DOWN", "button", "right"},
		{"left", "LEFT", "button", "right"},
		{"right", "RIGHT", "button", "right"},
		{"windowMinimize", "LEFTCTRL LEFTMETA DOWN", "macro", "top"},
		{"windowMaximize", "LEFTCTRL LEFTMETA UP", "macro", "top"},
		{"windowClose", "ALT F4", "macro", "top"},
	}

	userMacroCache[userID] = map[string]UserButton{}
	for i := range defaultButtons {
		buttonName := defaultButtons[i].Name
		userMacroCache[userID][buttonName] = defaultButtons[i]
	}

	buttons := map[string][]string{
		"bottom": {},
		"left":   {},
		"right":  {},
		"top":    {},
	}

	tx, err := db.BeginTx(ctx, pgx.TxOptions{})
	if err != nil {
		log.Printf("Unable to create transaction: %v\n", err)
		return
	}
	defer tx.Rollback(ctx)

	for i, button := range defaultButtons {
		_, err = tx.Exec(ctx, `
			INSERT INTO user_buttons (user_id, name, action, type, position, location)
			VALUES ($1, $2, $3, $4, $5, $6)
		`, userID, button.Name, button.Action, button.Type, i, button.Location)
		if err != nil {
			log.Printf("Error during transaction: %v\n", err)
			return
		}
		buttons[button.Location] = append(buttons[button.Location], button.Name)
	}

	if err := tx.Commit(ctx); err != nil {
		log.Printf("Error committing transaction: %v\n", err)
	}

	m = map[string]any{
		"success": true,
		"buttons": buttons,
	}
	return
}

func getUserButtons(ctx context.Context, userID int) (m map[string]any, err error) {
	m = map[string]any{}
	userMacroCache[userID] = map[string]UserButton{}
	log.Println("Getting buttons for user ID: ", userID)
	buttons := map[string][]string{
		"bottom": {},
		"left":   {},
		"right":  {},
		"top":    {},
	}

	rows, err := db.Query(ctx, `
		SELECT name, action, type, location, position 
		FROM user_buttons 
		WHERE user_id = $1
		ORDER BY position;
	`, userID)
	if err != nil {
		log.Printf("No buttons for user: %v\n Creating new buttons", err)
		m, err = createUserDefaultButtons(ctx, userID)
		return
	}
	defer rows.Close()

	found := false
	for rows.Next() {
		ub := UserButton{}
		var position int
		err = rows.Scan(&ub.Name, &ub.Action, &ub.Type, &ub.Location, &position)
		if err != nil {
			log.Printf("Error scanning row %v\n", err)
			return
		}
		found = true
		buttons[ub.Location] = append(buttons[ub.Location], ub.Name)
		userMacroCache[userID][ub.Name] = ub
	}

	log.Println("\n\n")
	log.Println(userMacroCache[userID])
	log.Println("\n\n")

	if !found {
		m, err = createUserDefaultButtons(ctx, userID)
	}

	m["buttons"] = buttons
	m["success"] = true
	return
}

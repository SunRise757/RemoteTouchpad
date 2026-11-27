package main

import (
	"context"
	"log"

	"github.com/jackc/pgx/v5"
)

var db *pgx.Conn
var ctx context.Context = context.Background()

func initDb() {
	//ALTER ROLE "admin" SUPERUSER CREATEDB CREATEROLE INHERIT LOGIN REPLICATION BYPASSRLS;

	//this should be in .env file
	dbUrl := "postgres://admin:password@localhost:5432/remote_touchpad"

	var err error
	db, err = pgx.Connect(ctx, dbUrl)
	if err != nil {
		log.Fatalf("Unable to connect to database: %v\n", err)
	}

	_, err = db.Exec(ctx, `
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
	_, err = db.Exec(ctx, `
		INSERT INTO users (id, username, password)
		VALUES (1, 'admin', $1)
		ON CONFLICT (username) DO NOTHING
	`, hashedPassword)

	if err != nil {
		log.Fatalf("Unable to add test user: %v\n", err)
		return
	}
}

type UserButton struct {
	Name     string
	Action   string
	Type     string
	Location string
}

func createUserDefaultButtons(ctx context.Context, userID int) (m map[string]any, err error) {
	m = map[string]any{}
	log.Println("creating user default buttons")
	_, err = db.Exec(ctx, `
		CREATE TABLE IF NOT EXISTS user_buttons (
			id SERIAL PRIMARY KEY,
			user_id INTEGER NOT NULL REFERENCES users(id) ON DELETE CASCADE,
			name VARCHAR(255) NOT NULL,
			action VARCHAR(255) NOT NULL,
			type VARCHAR(20) NOT NULL DEFAULT 'button',
				CHECK (type IN ('button', 'toggle', 'macro')),
			position INTEGER NOT NULL DEFAULT 0,
			location VARCHAR(20) NOT NULL,
        		CHECK (location IN ('bottom', 'right', 'left')),
			UNIQUE (user_id, name)
		)
	`)
	if err != nil {
		log.Printf("Unable to create table user_buttons: %v\n", err)
		return
	}

	defaultButtons := []UserButton{
		{"esc", "sec", "button", "left"},
		{"delete", "delete", "button", "left"},
		{"backspace", "backspace", "button", "left"},
		{"ctrl", "ctrl", "toggle", "bottom"},
		{"win", "win", "toggle", "bottom"},
		{"alt", "alt", "toggle", "bottom"},
		{"shift", "shift", "toggle", "bottom"},
		{"tab", "tab", "button", "bottom"},
		{"capslock", "capslock", "button", "bottom"},
		{"enter", "enter", "button", "bottom"},
		{"up", "up", "button", "right"},
		{"down", "down", "button", "right"},
		{"left", "left", "button", "right"},
		{"right", "right", "button", "right"},
	}
	buttons := map[string][]string{
		"bottom": {},
		"left":   {},
		"right":  {},
	}

	/*
	   buttons := []UserButton{
	   	{"esc", []string{"key", "1"}, "bottom"},
	   	{"win", []string{"key", "125"}, "bottom"},
	   	{"ctrl", []string{"key", "29"}, "bottom"},
	   	{"alt", []string{"key", "125"}, "bottom"},
	   	{"tab", []string{"key", "15"}, "bottom"},
	   	{"shift", []string{"key", "42"}, "bottom"},
	   	{"backspace", []string{"key", "14"}, "bottom"},
	   	{"delete", []string{"key", "111"}, "bottom"},
	   	{"enter", []string{"key", "28"}, "bottom"},
	   	{"capslock", []string{"key", "58"}, "bottom"},
	   	{"left", []string{"key", "105"}, "right"},
	   	{"right", []string{"key", "106"}, "right"},
	   	{"up", []string{"key", "103"}, "right"},
	   	{"down", []string{"key", "108"}, "right"},
	   }
	*/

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
	log.Println("Getting buttons for user ID: ", userID)
	buttons := map[string][]string{
		"bottom": {},
		"left":   {},
		"right":  {},
	}

	rows, err := db.Query(ctx, `
		SELECT name, position, location 
		FROM user_buttons 
		WHERE user_id = $1
		ORDER BY location;
	`, userID)
	if err != nil {
		log.Printf("No buttons for user: %v\n Creating new buttons", err)
		m, err = createUserDefaultButtons(ctx, userID)
		return
	}
	defer rows.Close()

	found := false
	for rows.Next() {
		var name, location string
		var position int
		err = rows.Scan(&name, &position, &location)
		if err != nil {
			log.Printf("Error scanning row %v\n", err)
			return
		}
		found = true
		buttons[location] = append(buttons[location], name)
	}

	if !found {
		m, err = createUserDefaultButtons(ctx, userID)
	}

	m["buttons"] = buttons
	m["success"] = true
	return
}

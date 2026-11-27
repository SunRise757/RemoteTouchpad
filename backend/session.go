package main

import (
	"errors"
	"log"
	"net/http"
)

func Authorize(r *http.Request) (id int, AuthError error) {
	id = -1
	AuthError = errors.New("Unauthorized")

	ctx := r.Context()
	//Get the Session Token from the Cookie
	st, err := r.Cookie("session_token")
	if err != nil || st.Value == "" {
		log.Println("session_token is not set ", err)
		return
	}

	//check db for cookie
	query := `SELECT id FROM users WHERE session_token = $1`
	err = db.QueryRow(ctx, query, st.Value).Scan(&id)
	if err != nil {
		log.Printf("User not found: %v\n", err)
		return
	}
	log.Println("Authorized user : ", id)
	AuthError = nil
	return
}

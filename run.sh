sudo docker build --target artifact --output type=local,dest=./ .
sudo docker compose  up -d

until [ "$(sudo docker inspect -f '{{.State.Health.Status}}' remotetouchpad-remote_touchpad_db-1)" = "healthy" ]; do
  sleep 1
done

./build/backend



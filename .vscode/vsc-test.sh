#this script ONLY works when running in vscode dev container using HOST's terminal 
#(>Terminal: Create New Integrated Terminal (Local))

sudo docker compose  up -d

until [ "$(sudo docker inspect -f '{{.State.Health.Status}}' remotetouchpad-remote_touchpad_db-1)" = "healthy" ]; do
  sleep 1
done

VSC_CONTAINER_NAME=$(docker ps --format '{{.ID}} {{.Image}}' | grep 'vsc-remotetouchpad-' | cut -d ' ' -f 1)

docker exec $VSC_CONTAINER_NAME ls

docker exec $VSC_CONTAINER_NAME sh -c '/opt/Qt/6.7.3/wasm_singlethread/bin/qt-cmake \
 -S /app/frontend/ \
 -B /app/build/ \
 -DQT_HOST_PATH=/opt/Qt/6.7.3/gcc_64'

docker exec $VSC_CONTAINER_NAME sh -c 'cmake --build /app/build/mobile --parallel'
  
docker exec $VSC_CONTAINER_NAME sh -c 'go -C /app/backend mod tidy'
docker exec $VSC_CONTAINER_NAME sh -c 'go -C /app/backend build -o /app/build/backend .'

./build/backend



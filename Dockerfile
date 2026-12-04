FROM fedora:44 AS base

WORKDIR /app

RUN dnf -y install python3 python3-pip git cmake ninja make qt6-qtbase-devel go\
    && dnf clean all \
    && pip install aqtinstall

#installing emscripten for qt wasm
RUN git clone --depth 1 https://github.com/emscripten-core/emsdk.git /opt/emsdk \
 && /opt/emsdk/emsdk install 3.1.50 \
 && /opt/emsdk/emsdk activate 3.1.50 
ENV EMSDK=/opt/emsdk

#installing qt wasm
RUN aqt install-qt linux desktop 6.7.3 linux_gcc_64 \
  --outputdir /opt/Qt \
  --modules qtwebsockets qtmultimedia \
 && aqt install-qt all_os wasm 6.7.3 wasm_singlethread \
  --outputdir /opt/Qt \
  --modules qtwebsockets qtmultimedia \
 && chmod +x /opt/Qt/6.7.3/wasm_singlethread/bin/* \
 && chmod +x /opt/Qt/6.7.3/wasm_singlethread/libexec/*

FROM base AS dev
WORKDIR /app
CMD ["sleep", "infinity"]

FROM base AS build

WORKDIR /app

#Building frontend
COPY frontend/ /app/frontend/
RUN /opt/Qt/6.7.3/wasm_singlethread/bin/qt-cmake \
 -S /app/frontend/ \
 -B /app/build/ \
 -DQT_HOST_PATH=/opt/Qt/6.7.3/gcc_64 \
 && cmake --build /app/build/mobile --parallel
  
#Building backend
COPY backend/ /app/backend/
RUN go -C /app/backend mod tidy \
 && go -C /app/backend build -o /app/build/backend .

FROM scratch AS artifact
COPY --from=build /app/build/mobile /build/mobile
COPY --from=build /app/build/backend /build

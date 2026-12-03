FROM fedora:44 AS build

WORKDIR /app

RUN dnf -y install python3 python3-pip git cmake ninja make qt6-qtbase-devel go\
    && dnf clean all \
    && pip install aqtinstall

RUN dnf -y install qt6-qtbase-devel && dnf clean all

#installing emscripten for qt wasm
RUN git clone --depth 1 https://github.com/emscripten-core/emsdk.git /app/emsdk \
 && /app/emsdk/emsdk install 3.1.50 \
 && /app/emsdk/emsdk activate 3.1.50 
ENV EMSDK=/app/emsdk

#installing qt wasm
RUN aqt install-qt linux desktop 6.7.3 linux_gcc_64 --outputdir /app/Qt
RUN aqt install-qt all_os wasm 6.7.3 wasm_singlethread --outputdir /app/Qt

RUN aqt install-qt linux desktop 6.7.3 linux_gcc_64 \
  --outputdir /app/Qt \
  --modules qtwebsockets
RUN aqt install-qt all_os wasm 6.7.3 wasm_singlethread \
  --outputdir /app/Qt \
  --modules qtwebsockets

RUN chmod +x /app/Qt/6.7.3/wasm_singlethread/bin/* \
 && chmod +x /app/Qt/6.7.3/wasm_singlethread/libexec/*


#Building frontend
COPY frontend/ /app/frontend/
RUN /app/Qt/6.7.3/wasm_singlethread/bin/qt-cmake \
 -S /app/frontend/ \
 -B /app/build/ \
 -DQT_HOST_PATH=/app/Qt/6.7.3/gcc_64 --debug-find-pkg=Qt6Widgets \
 && cmake --build /app/build/mobile --parallel
  
#Building backend
COPY backend/ /app/backend/
RUN go -C /app/backend mod tidy \
 && go -C /app/backend build -o /app/build/backend .

FROM scratch AS artifact
COPY --from=build /app/build/mobile /build/mobile
COPY --from=build /app/build/backend /build

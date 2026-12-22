FROM ubuntu:24.04
RUN apt-get update -qq && DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends xvfb xdotool imagemagick mtools dosfstools unzip openbox libqt6widgets6t64 libqt6multimedia6 libqt6svg6 libqt6opengl6t64 libqt6openglwidgets6t64 libsdl2-2.0-0 libarchive13t64 libenet7 libslirp0 libzstd1 libfaad2 libpcap0.8t64 libgl1-mesa-dri libgl1 libegl1 qt6-qpa-plugins >/dev/null
COPY melonDS /usr/local/bin/melonDS
RUN chmod +x /usr/local/bin/melonDS; ldd /usr/local/bin/melonDS | grep 'not found' || true

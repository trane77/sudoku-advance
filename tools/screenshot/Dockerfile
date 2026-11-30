FROM archlinux:latest
RUN pacman -Sy --noconfirm libmgba lua libpng gcc && pacman -Scc --noconfirm
COPY shot.c /shot.c
RUN gcc -O2 -o /usr/local/bin/shot /shot.c -lmgba -lpng

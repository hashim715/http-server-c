FROM gcc:13

WORKDIR /app
COPY epoll_echo.c .

RUN gcc -o epoll_echo epoll_echo.c

EXPOSE 8000

CMD ["./epoll_echo"]

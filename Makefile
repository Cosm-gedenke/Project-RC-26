build:
	gcc -O3 -g -Wall -Wextra -Wstrict-prototypes -Wunused-but-set-variable -Wunused-variable  -Wunused-parameter -Wold-style-definition conn/conn.c user_api/user_api.c  server/server.c app/app.c project.c -o project  	
run:
	./project -m 8080
debug:
	make build;./project -m 8080	 -d
clean:
	rm ./project

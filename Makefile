cc = gcc
prj = conways

src = ./src/
lib = ./bin/

all: compile run

compile:
	$(cc) $(src)*.c -o bin/$(prj).exe -I./src/ -L$(lib) -lsdl3

run:
	./bin/$(prj).exe

clean:
	rm ./bin/$(prj).exe
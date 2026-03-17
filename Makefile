CC      = gcc
CFLAGS  = -Wall -Wextra -std=c99 -g
LDFLAGS = -lm

# Main application
demo: main.o drawing.o
	$(CC) $(CFLAGS) -o demo main.o drawing.o $(LDFLAGS)

main.o: main.c drawing.h
	$(CC) $(CFLAGS) -c main.c

drawing.o: drawing.c drawing.h
	$(CC) $(CFLAGS) -c drawing.c

# Regression tester
regres: regres.c
	$(CC) $(CFLAGS) -o regres regres.c

# Build and run everything
all: demo regres
	@echo ""
	@echo "=== Running demo ==="
	./demo
	@echo ""
	@echo "=== Running regression ==="
	./regres

clean:
	rm -f *.o demo regres output.bmp

.PHONY: all clean

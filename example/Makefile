example: example.c Makefile
	gcc -o example example.c -I../include -L../build/lib64 -lmujoco -lccd -lfixture -lglfw3 -llodepng -lqhullcpp -lqhullstatic_r -lqhullstatic -lsimulate -ltinyobjloader -ltinyxml2 -lm -lstdc++ -flto -ffunction-sections -fdata-sections -Wl,--gc-sections

clean:
	rm example
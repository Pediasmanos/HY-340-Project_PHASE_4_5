# HY-340-Project_PHASE_4_5
Phase 4,5 of HY_340 Project


## Intermediate code generation: CSD5486, CSD5370, CSD5425

We made a makefile, according to the compilation steps provided in the project's instructions.

The project was tested on **neratzi** and everything works as expected.

To clean the directory:

    make clean

Compilation:

    make

To run:
    
    ./parser <input_file> <output_file>

* if no input file is specified: stdin will be chosen as input
* if no output file is specified: stdout will be chosen as output

Quads are generated and stored inside quads.txt

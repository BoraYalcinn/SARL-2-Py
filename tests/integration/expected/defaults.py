from sarl_runtime import Agent, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.a = 0
        self.b = 0.0
        self.c = False
        self.s = None
        self.o = None

if __name__ == "__main__":
    run(A)

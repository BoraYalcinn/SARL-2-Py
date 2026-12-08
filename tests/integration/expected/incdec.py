from sarl_runtime import Agent, Initialize, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.n = 0

    def on_Initialize(self):
        self.n += 1
        self.n += 1
        self.n -= 1
        self.n -= 1

if __name__ == "__main__":
    run(A)

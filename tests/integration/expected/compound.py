from sarl_runtime import Agent, Initialize, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.n = 10

    def on_Initialize(self):
        self.n += 2
        self.n -= 1
        self.n *= 3
        self.n %= 5

if __name__ == "__main__":
    run(A)

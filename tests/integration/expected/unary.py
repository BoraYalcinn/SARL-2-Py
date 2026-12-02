from sarl_runtime import Agent, Initialize, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.n = 7

    def on_Initialize(self):
        self.n = -self.n % 3
        self.n = not True

if __name__ == "__main__":
    run(A)

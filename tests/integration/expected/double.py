from sarl_runtime import Agent, Initialize, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.x = 3.14

    def on_Initialize(self):
        y = self.x * 2.5
        for i in range(0, 2 + 1):
            y = y + 1.5

if __name__ == "__main__":
    run(A)

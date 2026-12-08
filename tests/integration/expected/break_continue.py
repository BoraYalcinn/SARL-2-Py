from sarl_runtime import Agent, Initialize, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.i = 0

    def on_Initialize(self):
        while self.i < 10:
            self.i += 1
            if self.i == 3:
                continue
            if self.i == 6:
                break

if __name__ == "__main__":
    run(A)

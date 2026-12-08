from sarl_runtime import Agent, Initialize, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.n = 7

    def on_Initialize(self):
        d = float(self.n)
        t = str(self.n)
        b = bool(self.n)
        k = int(d)

if __name__ == "__main__":
    run(A)

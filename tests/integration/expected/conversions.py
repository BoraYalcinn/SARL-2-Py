from sarl_runtime import Agent, Initialize, run

class A(Agent):

    def __init__(self):
        super().__init__()
        self.d = 5.0

    def on_Initialize(self):
        n = 3
        e = float(n)
        f = 2.5
        g = int(f)

if __name__ == "__main__":
    run(A)

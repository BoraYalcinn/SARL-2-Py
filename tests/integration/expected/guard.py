from sarl_runtime import Agent, Initialize, Logging, Lifecycle, run

class A(Agent, Logging, Lifecycle):

    def __init__(self):
        super().__init__()
        self.n = 5

    def on_Initialize(self):
        if self.n > 3:
            self.info("big")
            self.killMe()

if __name__ == "__main__":
    run(A)

from sarl_runtime import Agent, Event, Behavior, Initialize, Logging, Lifecycle, run

class Ping(Event):
    pass

class Counter(Behavior, Logging):

    def __init__(self):
        super().__init__()
        self.n = 0

    def on_Ping(self):
        self.info("ping")

class A(Agent, Lifecycle):

    def on_Initialize(self):
        self.killMe()

if __name__ == "__main__":
    run(A)

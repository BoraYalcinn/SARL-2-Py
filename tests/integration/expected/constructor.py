from sarl_runtime import Agent, Event, Initialize, Logging, Lifecycle, run

class Ping(Event):

    def __init__(self, c):
        super().__init__()
        self.count = None
        self.count = c

class A(Agent, Logging, Lifecycle):

    def on_Initialize(self):
        p = Ping(3)
        self.info("c " + str(p.count))
        self.killMe()

if __name__ == "__main__":
    run(A)

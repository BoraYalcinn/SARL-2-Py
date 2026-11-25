from sarl_runtime import Agent, Event, run

class Ping(Event):

    def __init__(self):
        super().__init__()
        self.count = 0

class Calc(Agent):

    def __init__(self):
        super().__init__()
        self.total = 0

    def compute(self, a, b=2):
        r = a + b * 3
        if r > 10 and a != 0:
            self.total = self.total + r
        else:
            self.total = 0
        return r

if __name__ == "__main__":
    run(Calc)

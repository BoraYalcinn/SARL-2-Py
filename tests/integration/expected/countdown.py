from sarl_runtime import Agent, Event, Initialize, Destroy, Lifecycle, Schedules, Logging, AtomicInteger, run

class Element(Event):
    pass

class CountDownAgent(Agent, Lifecycle, Schedules, Logging):

    def __init__(self):
        super().__init__()
        self.counter = AtomicInteger(5)

    def on_Initialize(self):
        self.info("Initialize")

        def _closure_1():
            v = self.counter.decrementAndGet()
            self.info("Counter=" + str(v))
            if v <= 0:
                self.killMe()

        self.every(2000, _closure_1)

    def on_Destroy(self):
        self.info("Goodbye World!")

if __name__ == "__main__":
    run(CountDownAgent)

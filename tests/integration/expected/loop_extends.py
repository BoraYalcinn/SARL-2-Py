from sarl_runtime import Agent, Initialize, Logging, Lifecycle, run

class Base(Agent, Logging):
    pass

class Child(Base, Lifecycle):

    def on_Initialize(self):
        i = 0
        while i < 3:
            self.info("i " + str(i))
            i = i + 1
        self.killMe()

if __name__ == "__main__":
    run(Child)

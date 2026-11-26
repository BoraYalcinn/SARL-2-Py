from sarl_runtime import Agent, Initialize, Logging, Lifecycle, run

class B(Agent, Logging, Lifecycle):

    def max(self, a, b):
        if a > b:
            return a
        else:
            return b

    def on_Initialize(self):
        self.info("max " + str(self.max(3, 7)))
        self.killMe()

if __name__ == "__main__":
    run(B)

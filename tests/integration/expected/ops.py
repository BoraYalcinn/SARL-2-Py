from sarl_runtime import Agent, Initialize, Logging, Lifecycle, run

class A(Agent, Logging, Lifecycle):

    def on_Initialize(self):
        self.info("a " + str((1 + 2) * 3))
        self.info("b " + str((10 - 4 - 3)))
        self.info("c " + str((10 - (4 - 3))))
        self.info("d " + str((1 < 2 and 3 == 3 or False)))
        self.killMe()

if __name__ == "__main__":
    run(A)

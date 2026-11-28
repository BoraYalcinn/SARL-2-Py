from sarl_runtime import Agent, Initialize, Logging, Lifecycle, run

class A(Agent, Logging, Lifecycle):

    def on_Initialize(self):
        for i in range(0, 3 + 1):
            self.info("i " + str(i))
        for j in range(0, 2):
            self.info("j " + str(j))
        self.killMe()

if __name__ == "__main__":
    run(A)

from sarl_runtime import Agent, Initialize, Destroy, Lifecycle, Schedules, Logging, run

class HelloAgent(Agent, Lifecycle, Schedules, Logging):

    def on_Initialize(self):
        self.loggingName = "HelloAgent"
        self.info("Hello World!")
        self.in_(2000, lambda: self.killMe())

    def on_Destroy(self):
        self.info("Goodbye World!")

if __name__ == "__main__":
    run(HelloAgent)

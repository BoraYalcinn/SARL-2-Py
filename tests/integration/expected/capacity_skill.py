from sarl_runtime import Agent, Capacity, Skill, Initialize, Lifecycle, Logging, run

class Greeter(Capacity):

    def greet(self, name):
        return self._skill(Greeter).greet(name)

class GreeterImpl(Skill, Greeter, Logging):

    def greet(self, name):
        self.info("hi " + str(name))

class A(Agent, Greeter, Lifecycle):

    def on_Initialize(self):
        self.setSkill(GreeterImpl())
        self.greet("bora")
        self.killMe()

if __name__ == "__main__":
    run(A)

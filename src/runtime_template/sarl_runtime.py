import threading

class Event:
    pass

class Initialize(Event):
    pass

class Destroy(Event):
    pass


class Agent:
    def __init__(self):
        self._done = threading.Event() # every agent has its own flag

    def _dispatch(self,event):
        name = type(event).__name__ # take class name
        method_name = "on_" + name # form method name
        method = getattr(self,method_name,None) # does that agent has that method ?
        if method is not None:  # if yes call it
            method()


class Logging:
    loggingName = "Test2 Agent"

    def info(self,message):
        print(f"[{self.loggingName}] {message}")

class Schedules:
    def in_(self,delay_ms,task):
        timer = threading.Timer(delay_ms / 1000, task)
        timer.start()

class Lifecycle:
    def killMe(self):
        self._dispatch(Destroy()) # first destroy
        self._done.set() # then remove the flag

def run(agent_class):
    agent = agent_class()
    agent._dispatch(Initialize())
    agent._done.wait()

"""
=== First Test ===

class Test(Agent):
    def on_Initialize(self):
        print("Successfully Initialized!")

Test()._dispatch(Initialize()) # output should be "Successfully initialized"
Test()._dispatch(Destroy()) # output shoulde be nothing

=== Second Test ===

class Test2(Agent,Logging):
    def on_Initialize(self):
        self.loggingName = "Test2 Agent"
        self.info("Hello!")

Test2()._dispatch(Initialize()) # output should be [Test2 Agent] Hello!

=== Third Test ===

class Test3(Agent, Schedules):
    def on_Initialize(self):
        self.in_(1000, lambda : print("1 second has passed")) # output should be 1 second has passed

Test3()._dispatch(Initialize())
"""

import threading

class Event:
    pass

class Initialize(Event):
    pass

class Destroy(Event):
    pass

class Capacity:
    pass

class Skill:
    pass

class Behavior:
    def __init__(self, owner=None):
        self.owner = owner

class Agent:
    def __init__(self):
        self._done = threading.Event() # every agent has its own flag

    def _dispatch(self,event):
        name = type(event).__name__ # take class name
        method_name = "on_" + name # form method name
        method = getattr(self,method_name,None) # does that agent has that method ?
        if method is not None:  # if yes call it
            method()
    def setSkill(self, skill):
        # Install `skill` for every capacity it implements.
        if not hasattr(self, "_skills"):
            self._skills = {}
        for cls in type(skill).__mro__:
            if issubclass(cls, Capacity) and cls is not Capacity and not issubclass(cls, Skill):
                self._skills[cls] = skill

    def _skill(self, cap):
        skills = getattr(self, "_skills", {})
        if cap not in skills:
            raise RuntimeError("no skill installed for " + cap.__name__)
        return skills[cap]

class Logging:
    @property
    def loggingName(self):
        return getattr(self, "_loggingName", type(self).__name__)

    @loggingName.setter
    def loggingName(self, value):
        self._loggingName = value
    def info(self,message):
        print(f"[{self.loggingName}] {message}")

class Schedules:
    def in_(self,delay_ms,task):
        timer = threading.Timer(delay_ms / 1000, task)
        timer.start()
    def every(self,period_ms,task):
        def tick():
            if self._done.is_set():
                return
            start()
            task()
        def start():
            timer = threading.Timer(period_ms / 1000,tick)
            timer.daemon = True
            timer.start()
        start()

class AtomicInteger:
    def __init__(self, initial=0):
        self._value = initial
        self._lock = threading.Lock()   

    def decrementAndGet(self):
        with self._lock:
            self._value -= 1
            return self._value
    def incrementAndGet(self):
        with self._lock:
            self._value += 1
            return self._value
    def get(self):
        with self._lock:
            return self._value

    
class Lifecycle:
    def killMe(self):
        self._dispatch(Destroy()) # first destroy
        self._done.set() # then remove the flag

def run(agent_class):
    agent = agent_class()
    agent._dispatch(Initialize())
    agent._done.wait()


import unittest
from verify_stock import no_feature_c, no_feature_cmake, normalize

class GuardTests(unittest.TestCase):
    def test_c_stock_lines_restored(self):
        source = ["void stock(void) {", "    native();", "}"]
        patched = "\n".join(source[:1])+"\n#ifdef PIXSEL_LINK_EXPERIMENT\n    private();\n#if X\n    foo();\n#endif\n#endif\n"+"\n".join(source[1:])
        self.assertEqual(normalize(no_feature_c(patched)),source)

    def test_guard_alternative(self):
        self.assertEqual(no_feature_c("#if defined(PIXSEL_LINK_EXPERIMENT)\na\n#endif\nstock"),["stock"])

    def test_unconditional_code_remains_visible(self):
        self.assertEqual(no_feature_c("stock\nprivate();"),["stock","private();"])

    def test_outer_else_rejected(self):
        with self.assertRaises(AssertionError):
            no_feature_c("#ifdef PIXSEL_LINK_EXPERIMENT\na\n#else\nb\n#endif")

    def test_nested_else_allowed(self):
        self.assertEqual(no_feature_c("#ifdef PIXSEL_LINK_EXPERIMENT\n#if X\na\n#else\nb\n#endif\n#endif"),[])

    def test_unclosed_guard(self):
        with self.assertRaises(AssertionError):
            no_feature_c("#ifdef PIXSEL_LINK_EXPERIMENT\nprivate();")

    def test_cmake_default_off(self):
        original = ["add_library(base)"]
        candidate = 'option(PIXSEL_LINK_EXPERIMENT "x" OFF)\nif(PIXSEL_LINK_EXPERIMENT)\n  target_sources(base PRIVATE private.c)\nendif()\nadd_library(base)'
        self.assertEqual(no_feature_cmake(candidate), original)
        self.assertIn('option(PIXSEL_LINK_EXPERIMENT "x" ON)', no_feature_cmake('option(PIXSEL_LINK_EXPERIMENT "x" ON)'))

    def test_cmake_else_rejected(self):
        with self.assertRaises(AssertionError):
            no_feature_cmake("if(PIXSEL_LINK_EXPERIMENT)\nprivate()\nelse()\nother()\nendif()")

    def test_cmake_unclosed_guard(self):
        with self.assertRaises(AssertionError):
            no_feature_cmake("if(PIXSEL_LINK_EXPERIMENT)\nprivate()")

if __name__ == "__main__":
    unittest.main(verbosity=2)

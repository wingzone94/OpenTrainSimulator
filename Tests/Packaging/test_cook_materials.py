"""The UE process exit status does not catch all material fallback warnings."""
import sys
import unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Probe'))
from verify_cook import inspect

class CookShaders(unittest.TestCase):
    success='LogInit: Display: Success - 0 error(s), 1 warning(s)'
    def test_existing_nonmaterial_warning(self):
        self.assertEqual(inspect('LogLuminAPIImpl: Warning: MLSDK not found\n'+self.success)['status'],'PASS')
    def test_missing_completion_is_invalid(self):
        self.assertEqual(inspect('LogCook: Display: Cooked packages 1282 Packages Remain 0')['status'],'FAIL')
    def test_zero_exit_with_missing_material(self):
        for message in (
            'LogMaterial: Warning: Failed to compile Material for platform SF_METAL_SM5, Default Material will be used in game.',
            'LogMaterial: Display: (Node Multiply) Arithmetic between types float4 and float3 are undefined',
            "LogMaterial: Warning: Cooking a material resource that doesn't have a valid ShaderMap!",
            'LogShaderCompilers: Error: Compile error'):
            with self.subTest(message=message):
                result=inspect(message+'\n'+self.success)
                self.assertEqual(result['status'],'FAIL')
                self.assertEqual(result['shader_errors'][0]['line'],1)

if __name__=='__main__':unittest.main()
